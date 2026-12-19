"""Compile the polygon programs in the verified AFS members for the DC port.

The archives store polygon list, vertex list, Mesh and Model consecutively.
Use the spare high half of the vertex terminator for a direct index into the
linked run table. The low half remains CNK_CE. Nothing moves, including the
attributes and UVs that scripts edit in place. Archive offsets are relative
to the member so relocation and repeated loads need no binding or invalidation.
"""
from __future__ import annotations

from collections import Counter
from dataclasses import dataclass, field, replace
from hashlib import sha256
import math
import os
from pathlib import Path
import re
import struct
import sys

import assets
import shine_skaters
SHINE = Path(os.environ.get('SHINE', Path(__file__).resolve().parents[1] / 'external/shine'))
sys.path.insert(0, str(SHINE / 'tools'))
from contour import compile_contour

# Keep these bits in sync with ModelRun in engine/dc/ninja_cnk.c.
MATERIAL, TEXTURE, BLEND, LOCAL, LAST = 4, 8, 16, 32, 64
TAG = 0x8000
CONTOUR_TAG = 0x4000
VOLUME_TAG = 0x2000
END = b'\xff\x00\x00\x00'
VERTEX_WORDS = {34: 3, 35: 4, 41: 6, 42: 7}
MESH = struct.Struct('<II20xI')
HEADER = struct.Struct('<4H')


@dataclass(frozen=True)
class Run:
    back: int       # halfwords from the vertex list back to this run
    corners: int    # exact packet count before lighting and clipping
    strips: int
    prefix: int     # material and texture halfwords before the strip header
    mode: int


def surfaces(data, *, volumes=False):
    """Require all three pointers, the vertex extent and the owning object.

    Some archives use member-relative pointers. Others were linked into
    different load windows or get relocated after DMA. Derive the base from
    the back reference, then prove the two lists are adjacent to the mesh.
    """
    for match in re.finditer(END, data):
        mesh = match.end()
        if mesh & 3 or mesh + 76 > len(data):
            continue
        vertex, poly, owner = MESH.unpack_from(data, mesh)
        base = owner - mesh
        if not (base == 0 or 0x8c000000 <= base < 0x8d000000):
            continue
        v, p = vertex - base, poly - base
        if not poly or (v | p) & 3 or not 0 <= p < v <= mesh - 12:
            continue
        kind, size, first, count = HEADER.unpack_from(data, v)
        stride = VERTEX_WORDS.get(kind & 0x7fff)
        if not stride or not count or size != 1 + stride * count or v + (size + 2)*4 != mesh:
            continue
        if data[p] in (57, 255) or (data[p] in (56, 58) and not volumes):
            continue
        if data[p] == 56 and kind != 34:  # mixed P3/P4 collision data, not CNK_CV
            continue
        yield mesh, v, p, count


def footprint(points, lo, hi):
    """Fit a vertical box to the convex hull, retaining only large wins.

    All arithmetic through the fit is double precision. Inflate before
    rounding the center and the half axes independently to binary32.
    """
    corners = sorted(set((x, z) for x, _, z in points))
    area = (hi[0] - lo[0]) * (hi[2] - lo[2])
    if len(corners) < 3 or not area:
        return ()

    def hull(ordered):
        out = []
        for x, z in ordered:
            while len(out) >= 2:
                (ax, az), (bx, bz) = out[-2:]
                if (bx-ax)*(z-az) > (bz-az)*(x-ax):
                    break
                out.pop()
            out.append((x, z))
        return out[:-1]

    ring = hull(corners) + hull(reversed(corners))
    best = area * 0.5
    result = ()
    guard = (1 + sum(map(abs, (*lo, *hi)))) * 2**-15
    for i, (x, z) in enumerate(ring):
        a, b = x - ring[i-1][0], z - ring[i-1][1]
        length = math.sqrt(a*a + b*b)
        c, s = a / length, b / length
        u, w = zip(*((c*x + s*z, c*z - s*x) for x, z in ring))
        du, dw = max(u) - min(u), max(w) - min(w)
        if du * dw >= best:
            continue
        best = du * dw
        mu, mw = (min(u) + max(u)) / 2, (min(w) + max(w)) / 2
        dx, dy, dz = du/2 + guard, (hi[1]-lo[1])/2 + guard, dw/2 + guard
        result = (c*mu - s*mw, (lo[1]+hi[1])/2, s*mu + c*mw,
                  c*dx, s*dx, dy, -s*dz, c*dz)
    return struct.unpack('<8f', struct.pack('<8f', *result)) if result else ()


def triangle_volume(data, v, p, count):
    """Verify a single immutable triangle volume including all corner indices."""
    if (v - p < 20 or not 4 <= count <= 255 or
            HEADER.unpack_from(data, v) != (34, 3*count+1, 0, count)):
        return None
    kind, length, faces = struct.unpack_from('<3H', data, p)
    if (kind != 56 or not 0 < faces < 16384 or length != 2 + 3*faces
            or v - p != 2*(length+4) or data[v-4:v] != END):
        return None
    if max(struct.unpack_from(f'<{3*faces}H', data, p+6)) >= count:
        return None
    points = list(struct.iter_unpack('<3f', data[v+8:v+8+12*count]))
    if any(not abs(value) < 2**30 for point in points for value in point):
        return None
    lo = tuple(map(min, zip(*points)))
    hi = tuple(map(max, zip(*points)))
    return count, faces, lo, hi, footprint(points, lo, hi)


def contour(data, v, p, count):
    """An immutable volume strip list immediately precedes its XYZ data."""
    if v - p < 20 or HEADER.unpack_from(data, v) != (34, 3*count+1, 0, count):
        return None
    kind, length, strips = struct.unpack_from('<3H', data, p)
    if (kind != 58 or length < 6 or length > 255 or not 0 < strips <= 255
            or v - p != 2*(length+4) or data[v-4:v] != END):
        return None
    indices = struct.unpack_from(f'<{length-1}h', data, p+6)
    links = compile_contour(count, indices, strips)
    return (count, length, strips, links) if links else None


def decode(data, v, p, count):
    """Validate every signed strip and compile live parameter locations.

    A run can inherit all state from the preceding joint. The two-bit format
    selects plain, UV/256 or UV/1024. Unknown commands stay on the interpreter.
    """
    runs = []
    words = memoryview(data)[p:v].cast('B')
    half = struct.Struct('<H').unpack_from
    signed = struct.Struct('<h').unpack_from
    end = v - p
    if end & 3 or not end or end // 2 > 65535:
        return ()
    at = 0
    while at + 2 <= end:
        start = at
        mode = 0
        if half(words, at)[0] == 255:
            if not runs or end - at > 4:
                return ()
            runs[-1] = replace(runs[-1], mode=runs[-1].mode | LAST)
            return tuple(runs)
        if words[at] == 1:
            mode |= BLEND
            at += 2
            if at + 2 <= end and half(words, at)[0] == 0:
                at += 2
        elif 17 <= words[at] <= 23:
            size = 2 * (words[at] & 7).bit_count()
            if at + 4 > end or half(words, at + 2)[0] != size:
                return ()
            mode |= MATERIAL
            at += 4 + size*2
        if at + 4 <= end and words[at] == 8:
            mode |= TEXTURE
            at += 4
        if at + 6 > end or words[at] not in (64, 65, 66):
            return ()
        fmt = words[at] - 64
        stride = 6 if fmt else 2
        n = half(words, at + 4)[0]
        limit = at + 4 + 2 * half(words, at + 2)[0]
        if not 0 < n < 0x4000 or limit > end:
            return ()
        t = at + 6
        corners = 0
        local = True
        for _ in range(n):
            if t + 2 > limit:
                return ()
            length = abs(signed(words, t)[0])
            t += 2
            if length < 3 or t + length * stride > limit:
                return ()
            for a in range(t, t + length * stride, stride):
                if half(words, a)[0] >= count:
                    local = False   # valid cross-joint reference
            t += length * stride
            corners += length
        if limit - t not in (0, 2) or corners > 65535:
            return ()
        runs.append(Run((end - start)//2, corners, n, (at-start)//2,
                        mode | fmt | (LOCAL if local else 0)))
        at = limit
    return ()


@dataclass
class Catalog:
    runs: list[Run] = field(default_factory=list)
    starts: dict[tuple, int] = field(default_factory=dict)
    tags: dict[str, list[tuple[int, int]]] = field(default_factory=dict)
    contours: dict[tuple, int] = field(default_factory=dict)
    volumes: dict[tuple, int] = field(default_factory=dict)
    skaters: list = field(default_factory=list)
    volume_count: int = 0
    contour_count: int = 0
    skipped: int = 0

    def add(self, name, offset, data):
        play = name == 'JETRADIO/PLAYER.AFS' and data[:4] == b'PLAY'
        programs = {}
        for mesh, v, p, count in surfaces(data, volumes=True):
            if data[p] == 56:
                shape = triangle_volume(data, v, p, count)
                if not shape:
                    self.skipped += 1
                    continue
                slot = self.volumes.setdefault(shape, len(self.volumes))
                if slot >= VOLUME_TAG:
                    raise ValueError('Shine volume table exceeds 13-bit addressing')
                self.tags.setdefault(name, []).append((offset + mesh - 2, VOLUME_TAG | slot))
                self.volume_count += 1
                continue
            if data[p] == 58:
                shape = contour(data, v, p, count)
                if not shape:
                    self.skipped += 1
                    continue
                slot = self.contours.setdefault(shape, len(self.contours))
                if slot >= CONTOUR_TAG:
                    raise ValueError('Shine contour table exceeds 14-bit addressing')
                self.tags.setdefault(name, []).append((offset + mesh - 2, CONTOUR_TAG | slot))
                self.contour_count += 1
                continue
            runs = decode(data, v, p, count)
            if not runs:
                self.skipped += 1
                continue
            if runs not in self.starts:
                self.starts[runs] = len(self.runs)
                self.runs.extend(runs)
            tag = self.starts[runs]
            if tag >= TAG:
                raise ValueError('Shine model table exceeds 15-bit addressing')
            self.tags.setdefault(name, []).append((offset + mesh - 2, tag | TAG))
            if play:
                programs[mesh] = v, runs, tag
        if play and (pair := shine_skaters.compile_pair(data, programs)):
            self.skaters.append(pair)

    def instructions(self):
        """Fit eight runs per cache line, keeping common operations together.

        The strip count already lives in the same halfword-aligned header
        as the flags. The length high byte shares a slot with the operation
        so even a >255-corner run takes four bytes.
        """
        def op(run):
            return (run.corners & ~255, run.prefix, run.mode)

        freq = Counter(map(op, self.runs))
        if len(freq) > 256:
            raise ValueError('Shine model operation table exceeds 8-bit addressing')
        ops = {key: i for i, (key, _) in enumerate(freq.most_common())}
        return ops, [(r.back, r.corners & 255, ops[op(r)]) for r in self.runs]

    def emit(self):
        ops, runs = self.instructions()
        lines = ['_Alignas(32) static const ModelOp model_ops[] = {']
        lines.extend(f'    {{{extra}, {prefix}, {mode}}},' for extra, prefix, mode in ops)
        if not ops:
            lines.append('    {0},')
        lines.extend(['};', '_Alignas(32) static const ModelRun model_runs[] = {'])
        lines.extend(f'    {{{back}, {corners}, {op}}},' for back, corners, op in runs)
        if not self.runs:
            lines.append('    {0},')
        return '\n'.join(lines + ['};', f'#define MODEL_RUNS {len(self.runs)}U', ''])

    def emit_contours(self):
        volumes = ['_Alignas(32) static const ModelVolume model_volumes[] = {']
        boxes = ['_Alignas(32) static const ModelBox model_boxes[] = {']
        def floats(values):
            return '{' + ', '.join(f'{f.hex()}F' for f in values) + '}'

        for count, faces, low, high, box in self.volumes:
            slot = 0
            if box:
                slot = len(boxes)
                boxes.append(f'    {floats(box)},')
            if slot > 255:
                raise ValueError('Shine volume boxes exceed 8-bit addressing')
            header = 34 | ((1 + 3*count) << 16)
            volumes.append(f'    {{{header}, {faces}, {count}, {slot}, {floats(low)}, {floats(high)}}},')
        lines = [f'#define MODEL_VOLUMES {len(self.volumes)}U',
                 f'#define MODEL_BOXES {len(boxes)-1}U']
        if self.volumes:
            lines.extend([*volumes, '};'])
        if len(boxes) > 1:
            lines.extend([*boxes, '};'])
        links = ['_Alignas(32) static const ShineContourLink contour_faces[] = {']
        shapes = ['_Alignas(32) static const ShadowJoint contour_joints[] = {']
        total = 0
        for count, length, strips, faces in self.contours:
            shapes.append(f'    {{{total}, {len(faces)}, {count}, {length}, {strips}}},')
            for face in faces:
                links.append('    {' + ', '.join(map(str, face)) + '},')
            total += len(faces)
        if total > 65535:
            raise ValueError('Shine contour faces exceed 16-bit addressing')
        if total:
            lines.extend([*links, '};', *shapes, '};'])
        return '\n'.join([*lines, f'#define CONTOUR_JOINTS {len(self.contours)}U', ''])

    def digest(self):
        check = sha256(self.emit().encode())
        check.update(self.emit_contours().encode())
        check.update(shine_skaters.emit(self.skaters).encode())
        for name, tags in self.tags.items():
            check.update(name.encode() + b'\0')
            for offset, tag in tags:
                check.update(struct.pack('<IH', offset, tag))
        return check.hexdigest()

    def tagged(self, name, raw):
        out = bytearray(raw)
        for offset, tag in self.tags[name]:
            if offset & 3 != 2 or out[offset-2:offset+2] != END:
                raise ValueError(f'{name} changed at model tag {offset:#x}')
            struct.pack_into('<H', out, offset, tag)
        return out


def compile_archives():
    catalog = Catalog()
    for name, digest in sorted(assets.checksums(assets.MANIFEST).items()):
        if not name.endswith('.AFS'):
            continue
        path = assets.OUTPUT / name
        if not path.is_file():
            continue
        if assets.file_hash(path) != digest:
            raise ValueError(f'{path} differs from {assets.RELEASE.label}')
        with path.open('rb') as stream:
            for member in assets.members(path):
                stream.seek(member.offset)
                catalog.add(name, member.offset, stream.read(member.size))
    return catalog


def generate(include, stub):
    catalog = Catalog() if stub else compile_archives()
    (include / 'shine_models.inc').write_text(catalog.emit())
    (include / 'shine_contours.inc').write_text(catalog.emit_contours())
    (include / 'shine_skaters.inc').write_text(shine_skaters.emit(catalog.skaters))
    surfaces = sum(map(len, catalog.tags.values())) - catalog.volume_count - catalog.contour_count
    print(f'Compiled {surfaces} surfaces into {len(catalog.runs)} shared runs, '
          f'{catalog.contour_count} shadows into {len(catalog.contours)} contours, '
          f'{catalog.volume_count} triangle volumes into {len(catalog.volumes)} bounds, '
          f'{len(catalog.skaters)} skater pairs, {catalog.skipped} unsupported')
    return catalog.digest() if catalog.tags else None


def stage(directory: Path, worlds: Path, expected: str):
    """Recreate the exact link-time catalog before patching temporary copies."""
    catalog = compile_archives()
    if catalog.digest() != expected:
        raise ValueError('Shine model archive bindings differ from the linked table')
    directory.mkdir()
    for name in catalog.tags:
        source = assets.OUTPUT / name
        if name == 'JETRADIO/STAGECHK.AFS':
            source = worlds
        path = directory / source.name
        path.write_bytes(catalog.tagged(name, source.read_bytes()))
        yield name, path, assets.file_hash(path)
