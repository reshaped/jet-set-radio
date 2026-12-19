"""Compile the two crowd views. Both preserve ordered Ninja joint writes."""
from __future__ import annotations

from dataclasses import dataclass
import re
import struct

import assets
import shine_bounds

# src/archives/requests.c loads one of these banks at STAGE_ENEMY_BUFFER.
BANKS = (('a', 47), ('b', 49), ('c', 51), ('e', 53))
BANK_BASE = 0x8cad0000
ENEMY_BASE = 0x8ca00000
POINTS = 128


@dataclass(frozen=True)
class Body:
    root: int
    joints: tuple
    corners: tuple
    runs: tuple
    clip_count: int = 0
    walk: tuple = ()
    depth: int = 0
    starts: tuple = ()
    surfaces: tuple = ()
    triangles: tuple = ()


# CrowdSurface.flags in engine/dc/crowd.h
NEW_PAINT, END_JOINT, LOCAL, UVN = 1, 2, 4, 8


class Unsupported(Exception):
    """A legal model that requires the full renderer."""


def bake(data, root):
    """Follow the motion walk. Resolve every strip index at its time of use."""
    def read(fmt, address):
        offset = address - BANK_BASE
        if offset < 0 or offset + struct.calcsize('<' + fmt) > len(data):
            raise ValueError(f'crowd address outside bank: {address:#x}')
        return struct.unpack_from('<' + fmt, data, offset)

    visited = set()

    # A sibling restores the parent once saved before its first child.
    # A single child can keep using XMTRX. Neither needs to chase the
    # linked tree or update the Ninja stack when drawing a verified clip.
    ops = []
    depth = 1
    ready = True

    def walk(node, level=0):
        nonlocal ready, depth
        first = True
        while node:
            if node in visited:
                raise ValueError(f'cycle or shared joint at {node:#x}')
            visited.add(node)
            flags, mesh, child, sibling = read('II36xII', node)
            branch = level + (0 if first and not sibling else 1)
            depth = max(depth, branch + 1)
            if not mesh or mesh + 24 != node or branch > 3 or not flags & 2:
                ready = False
            if mesh:
                action = 0 if first and not sibling else branch if first else 4 + branch
                ops.append(action | (0 if flags & 4 else 8) | (0 if flags & 1 else 16))
                yield mesh
            yield from walk(child, branch)
            node = sibling
            first = False

    joints, corners, runs = [], [], []
    starts, surfaces, triangles = [], [], []
    cel = True
    writers = {}
    points = clip_count = 0
    material = texture = None
    for mesh in walk(root):
        vertex, poly = read('II', mesh)
        if not vertex or not poly:
            raise Unsupported
        kind, size, start, count = read('4H', vertex)
        if kind not in (41, 0x8029) or not count or size != 1 + 6 * count:
            raise Unsupported
        if read('H', vertex + 4 * (size + 1))[0] != 255:
            raise Unsupported
        if points + count > POINTS or (not points and kind & 0x8000):
            raise Unsupported
        if vertex + (size + 2) * 4 != mesh:
            ready = False
        joints.append((vertex, count))
        starts.append(start)
        if start + count > POINTS or (not points and start):
            cel = False
        first = len(surfaces)
        # Later joints may overwrite a slot while earlier strips still use it.
        for j in range(count):
            writers[start + j] = points + j
        points += count
        clip_count = clip_count + count if kind & 0x8000 else count
        while (header := read('H', poly)[0]) != 255:
            kind = header & 255
            if kind == 8:
                texture = read('I', poly)[0]
                poly += 4
                continue
            size, = read('H', poly + 2)
            end = poly + (size + 2) * 2
            if kind == 17 and size == 2:
                material = (header, read('I', poly + 4)[0])
            elif header in (0x640, 0x1640, 0x641, 0x1641, 0x642, 0x1642):
                if not material or (kind != 64 and texture is None):
                    raise Unsupported
                # Easy obtains culling from the live context. The double-sided
                # bit has no effect here. Preserve texture state on plain runs.
                state = (*material, texture or 0, kind != 64)
                flags = UVN if kind == 65 else 0
                if not runs or runs[-1][1:] != state:
                    runs.append((len(corners), *state))
                    triangles.append(0)
                    flags |= NEW_PAINT
                info, = read('H', poly + 4)
                ptr = poly + 6
                if not info & 0x3fff:
                    raise Unsupported
                delta = (ptr - vertex) // 2
                if info > 255 or not -32768 <= delta <= 32767:
                    cel = False
                local = True
                for _ in range(info & 0x3fff):
                    n = abs(read('h', ptr)[0])
                    ptr += 2
                    if n < 3:
                        raise Unsupported
                    triangles[-1] += n - 2
                    for i in range(n):
                        slot, = read('H', ptr)
                        ptr += 2
                        if slot not in writers:
                            raise Unsupported
                        local &= slot < count
                        u = v = 0
                        if kind != 64:
                            u, v = read('hh', ptr)
                            ptr += 4
                            if kind == 65:
                                u, v = u * 4, v * 4
                            if not (-32768 <= u <= 32767 and -32768 <= v <= 32767):
                                raise Unsupported
                        if i >= 2:
                            ptr += 2 * (info >> 14)
                        corners.append((writers[slot], 0xf000 if i + 1 == n else 0xe000, u, v))
                if end - ptr not in (0, 2):
                    raise ValueError(f'invalid crowd strip length at {poly:#x}')
                surfaces.append((delta, info, flags | (LOCAL if local else 0)))
            else:
                raise Unsupported
            poly = end
        if len(surfaces) == first:
            cel = False
        else:
            delta, info, flags = surfaces[-1]
            surfaces[-1] = (delta, info, flags | END_JOINT)
    if not runs or len(runs) > 255 or len(corners) > 65535:
        raise Unsupported
    if runs[-1][1:4] != (*material, texture or 0):
        raise Unsupported
    compiled = ready and len(joints) in (3, 11)
    return Body(root, tuple(joints), tuple(corners), tuple(runs), clip_count,
                tuple(ops) if compiled else (), depth if compiled else 0,
                tuple(starts), tuple(surfaces) if cel else (), tuple(triangles))


def sample(point, command, u, v):
    a, b = struct.unpack('<II', struct.pack('<ff', u / 1024, v / 1024))
    if (a | b) & 4095 or not 0 <= point < 256 or command not in (0xe000, 0xf000):
        raise ValueError('crowd sample cannot preserve full UV precision')
    return a | (point << 4), b | (command >> 4)


def paint(attr, color, texture, textured):
    """Fold constant blend and sampling bits. Resolve the texture in the live bank."""
    select = texture >> 16
    sampling = ((texture & 0xf000) << 3) | (texture & 0xf00) | ((select & 0x6000) >> 1)
    slot = (select & 0x1fff) + 1 if texture else 0
    rgba = tuple((color >> shift) & 255 for shift in (24, 16, 8, 0))
    return (attr << 18) & 0xfc000000, sampling, slot, int(textured), rgba


def clips(data, pointers):
    """Prove the dense key layout used by the two crowd walks.

    Eleven-joint clips start with the root positions followed by consecutive
    short rotation arrays. Three-joint clips repeat position and rotation at
    each joint, with only the next position rounded up to a word boundary.
    """
    layout = []
    for address in sorted(set(pointers)):
        at = address - BANK_BASE
        if at < 0 or at & 3 or at+8 > len(data):
            raise ValueError(f'crowd motion outside bank: {address:#x}')
        index, frames, start = struct.unpack_from('<HHI', data, at)
        count, extra = divmod(address - start, 16)
        if (index != 17 or extra or count not in (3, 11) or start < BANK_BASE or
                not 0 < frames <= 255):
            continue
        key = struct.unpack_from('<I', data, start-BANK_BASE+4)[0]
        if key < BANK_BASE or key & 3:
            continue
        for joint in range(count):
            pos = count == 3 or joint == 0
            bind = key if pos else 0
            if pos:
                key += 12 * frames
            track = struct.unpack_from('<4I', data, start-BANK_BASE + joint*16)
            if track != (16 + pos, bind, key, 0):
                break
            key += 6 * frames
            if count == 3:
                key = (key + 3) & ~3
        else:
            if key <= start:
                layout.append((address, count, frames))
    return tuple(layout)


def compile_clips(include):
    path = assets.OUTPUT / 'JETRADIO/ENEMY.AFS'
    members = assets.members(path)
    result = []
    with path.open('rb') as stream:
        for name, ordinal in BANKS:
            member = members[ordinal]
            stream.seek(member.offset)
            data = stream.read(member.size)
            pointers = []
            for suffix in ('motions', 'extra_motions'):
                table = include / 'content' / f'crowd_{name}_{suffix}.inc'
                pointers.extend(ENEMY_BASE + int(s, 16) for s in re.findall(
                    r'\(Motion \*\)\(enemy_buffer \+ (0x[\da-fA-F]+)\)', table.read_text()))
            result.append(clips(data, pointers))
    return result


def emit_clips(banks):
    """Share a checked sparse lookup among banks with identical motion layout."""
    if not banks or not all(banks):
        return ['#define CROWD_CLIP_SLOTS 0U']
    layouts = []
    bases = []
    for bank in banks:
        base = bank[0][0]
        bases.append(f'{base:#x}u')
        layouts.append(tuple((addr-base, n, f) for addr, n, f in bank))
    if not all(a == layouts[0] for a in layouts):
        return ['#define CROWD_CLIP_SLOTS 0U']
    layout = layouts[0]
    if any(k & 3 or k // 4 > 65535 for k, _, _ in layout):
        return ['#define CROWD_CLIP_SLOTS 0U']
    # Pick the largest power-of-two step that keeps a unique index.
    shift = next(n for n in range(16, 1, -1)
                 if len({k >> n for k, _, _ in layout}) == len(layout))
    size = 1 + (layout[-1][0] >> shift)
    if size > 256:
        return ['#define CROWD_CLIP_SLOTS 0U']
    lines = [f'#define CROWD_CLIP_SLOTS {size}U', f'#define CROWD_CLIP_SHIFT {shift}U',
             'static const uintptr_t crowd_clip_base[] = {' + ', '.join(bases) + '};',
             '_Alignas(32) static const CrowdClip crowd_clips[CROWD_CLIP_SLOTS] = {']
    offsets = {}
    for k, n, f in layout:
        index = offsets.get(n, 0)
        lines.append(f'    [{k >> shift}] = {{{k // 4}, {n}, {f}, {index}}},')
        offsets[n] = index + 1
    return lines + ['};']


def compile_bounds(bodies, banks):
    """A dense envelope index per clip within each joint count."""
    path = assets.OUTPUT / 'JETRADIO/ENEMY.AFS'
    members = assets.members(path)
    envelopes = {}
    with path.open('rb') as stream:
        for index, (_, ordinal) in enumerate(BANKS):
            member = members[ordinal]
            stream.seek(member.offset)
            data = stream.read(member.size)
            clips = [shine_bounds.phases(data, BANK_BASE, c) for c in banks[index]]
            for bank, slot, body in bodies:
                if index == bank and body.walk:
                    joints = shine_bounds.hierarchy(data, BANK_BASE, body)
                    boxes = [shine_bounds.envelope(joints, keys) for keys in clips
                             if len(keys) == len(joints)]
                    if boxes:
                        envelopes[bank, slot] = boxes
    return shine_bounds.group(envelopes)


def emit(bodies, banks=()):
    lines = emit_clips(banks)
    bounds = compile_bounds(bodies, banks) if banks and all(banks) else {}
    groups = {}
    table = ['static const CrowdBody *const crowd_models[4][59] = {']
    shared = {}
    surfaces = {}
    paints = {}
    for _, _, body in bodies:
        for _, *state in body.runs:
            paints.setdefault(paint(*state), len(paints))
    if paints:
        lines.append('_Alignas(32) static const CrowdPaint crowd_paints[] = {')
        for blend, sampling, slot, textured, rgba in paints:
            diffuse = ', '.join(f'{value} * COLOR_BYTE_SCALE' for value in rgba)
            lines.append(f'    {{{blend:#x}u, {sampling:#x}u, {slot}, {textured}, {{{diffuse}}}}},')
        lines.append('};')
    for bank, slot, body in bodies:
        key = f'crowd_{bank}_{slot}'
        if body.corners not in shared:
            shared[body.corners] = key
            lines.append(f'_Alignas(32) static const ShineLitSample {key}_corners[] = {{')
            for point, command, u, v in body.corners:
                a, b = sample(point, command, u, v)
                lines.append(f'    {{{a:#x}u, {b:#x}u}},')
            lines.append('};')
        lines.append(f'static const CrowdJoint {key}_joints[] = {{')
        for i, (vertex, count) in enumerate(body.joints):
            flags = body.walk[i] if body.walk else 0
            start = body.starts[i] if body.starts else 0
            lines.append(f'    {{(const void *){vertex:#x}u, {count}, {flags}, {start}}},')
        lines.append('};')
        lines.append(f'static const CrowdRun {key}_runs[] = {{')
        ends = [r[0] for r in body.runs[1:]] + [len(body.corners)]
        for i, ((start, *state), end) in enumerate(zip(body.runs, ends)):
            triangles = body.triangles[i] if body.surfaces else 0
            lines.append(f'    {{crowd_paints + {paints[paint(*state)]}, {end-start}, {triangles}}},')
        lines.append('};')
        if body.surfaces and body.surfaces not in surfaces:
            surfaces[body.surfaces] = f'{key}_surfaces'
            lines.append(f'static const CrowdSurface {key}_surfaces[] = {{')
            for delta, count, flags in body.surfaces:
                lines.append(f'    {{{delta}, {count}, {flags}}},')
            lines.append('};')
        cel = surfaces.get(body.surfaces, 'NULL')
        boxes = bounds.get((bank, slot))
        if boxes and boxes not in groups:
            groups[boxes] = f'{key}_bounds'
            lines.append(f'static const CrowdBounds {key}_bounds[] = {{')
            for x, below, above, z in boxes:
                lines.append(f'    {{{x}, {below}, {above}, {z}}},')
            lines.append('};')
        bound = groups.get(boxes, 'NULL')
        cel_clip_count = 0
        for start, (_, count) in zip(body.starts, body.joints):
            cel_clip_count = count + (cel_clip_count if start else 0)
        lines.append(f'static const CrowdBody {key} = {{(const void *){body.root:#x}u, '
                     f'{key}_joints, {key}_runs, {shared[body.corners]}_corners, '
                     f'{len(body.joints)}, {len(body.runs)}, {len(body.corners)}, '
                     f'{body.clip_count}, {body.depth}, {cel_clip_count}, {cel}, {bound}}};')
        table.append(f'    [{bank}][{slot}] = &{key},')
    return '\n'.join(lines + (table if bodies else table + ['    {0},']) + ['};', ''])


def compile_models(include):
    path = assets.OUTPUT / 'JETRADIO/ENEMY.AFS'
    if assets.RELEASE.region != 'us' or not path.is_file():
        return []
    if assets.file_hash(path) != assets.checksums(assets.MANIFEST)['JETRADIO/ENEMY.AFS']:
        raise ValueError(f'{path}: unrecognized crowd archive')
    members = assets.members(path)
    bodies = []
    with path.open('rb') as stream:
        for bank, (name, ordinal) in enumerate(BANKS):
            member = members[ordinal]
            stream.seek(member.offset)
            data = stream.read(member.size)
            table = (include / 'content' / f'crowd_{name}_models.inc').read_text()
            for slot, line in enumerate(table.splitlines()):
                if line.strip() == '0,':
                    continue
                match = re.fullmatch(r'\s*\(Model \*\)\(enemy_buffer \+ (0x[\da-fA-F]+)\),', line)
                if not match or slot >= 59:
                    raise ValueError(f'unrecognized crowd model entry: {line}')
                root = ENEMY_BASE + int(match[1], 16)
                try:
                    bodies.append((bank, slot, bake(data, root)))
                except Unsupported:
                    continue
    return bodies


def generate(include, stub):
    bodies = [] if stub else compile_models(include)
    banks = compile_clips(include) if bodies else []
    (include / 'shine_crowds.inc').write_text(emit(bodies, banks))
    print(f'Compiled {len(bodies)} crowd bodies into {sum(len(b.runs) for _, _, b in bodies)} runs')
