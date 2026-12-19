"""Bound ordered runs of fixed placements before their matrix pushes."""
from __future__ import annotations

from collections import Counter
from dataclasses import dataclass
from math import ceil, cos, dist, hypot, isfinite, sin, tau
from pathlib import Path
from struct import iter_unpack, pack, unpack_from
from tempfile import TemporaryDirectory

import content
import scenery_program


BASE = content.BUFFERS['stage_buffer']
LIMIT = 0x2a0000  # zone textures can replace geometry above this point
PLACEMENT_END = 0x2e0000  # mission data follows the placement rows
MAX_ROW = 96
MAX_RUN = 8
NO_SPHERE = 65535
# The camera cone is more sensitive to spread than a district's XZ range.
# Limit the distance from the first placement in a run, in world units.
SPHERE_SPAN = 112
RANGE_SPAN = 240
# Keep the order of SceneryGroup in engine/dc/cells.h. Shibuya's scenery
# tests individual placements. Only its shadows use the row planner.
GROUPS = ((1, 5), (2, 0), (2, 1), (2, 2), (2, 4),
          (3, 0), (3, 1), (3, 2), (3, 4),
          (5, 0), (5, 1), (5, 2), (5, 3), (6, 0), (6, 1), (6, 2))
SHADOWS = {(1, 5), (2, 4), (5, 3)}
SCALED = {(2, 0), (2, 2), (3, 2), (3, 4), (5, 2), (6, 2)}


def stage_entries():
    """Include the two singleton model tables defined directly in models.c.
    Each is followed by its matching textures, then the group 2 models."""
    singletons = []
    for entry in content.entries():
        if entry.name.startswith('stage'):
            yield entry
        if entry.name in ('stage1_group2_models', 'stage6_group2_models'):
            count = 1 if entry.name.startswith('stage1_') else 2
            name = entry.name.replace('_group2_', '_group1_')
            singletons.append(content.Entry(name, entry.address - 8 * count, count, 'stage_model'))
    yield from singletons


@dataclass(frozen=True)
class Row:
    group: int
    cell: int
    address: int
    checksum: int
    count: int
    uses: int
    blocks: tuple[tuple[int, ...], ...]
    placements: tuple[int, ...]

    @property
    def size(self):
        return 16 + 12 * len(self.blocks) + 2 * len(self.placements)


@dataclass(frozen=True)
class Sphere:
    center: tuple[float, float, float]
    radius: float
    spread: float = 0
    scaled: bool = False


def transform(sphere, position, rotation, scale):
    """Turn the center for yaw-only placements. Other rotations keep
    the whole orbit, without assuming an Euler order."""
    stretch = max(map(abs, scale))
    x, y, z = (v * k for v, k in zip(sphere.center, scale))
    spread = sphere.spread * stretch
    if rotation[0] or rotation[2]:
        spread += hypot(x, y, z)
        x = y = z = 0
    elif rotation[1]:
        angle = (rotation[1] & 65535) * tau / 65536
        c, s = cos(angle), sin(angle)
        spread += hypot(x, z) / 1024  # widen for FSCA and float products
        x, z = x * c + z * s, z * c - x * s
    center = position[0] + x, position[1] + y, position[2] + z
    radius = sphere.radius * stretch if sphere.scaled else sphere.radius
    return Sphere(center, radius, spread, sphere.scaled)


def mesh_box(data, mesh, limit, shadow):
    """Enclose every corner of the vertex box under any placement rotation."""
    vertices, polygons = unpack_from('<II', data, mesh)
    offset = vertices - BASE
    if offset & 3 or not 0 <= offset <= limit - 8:
        return None
    kind, words, base, count = unpack_from('<4H', data, offset)
    if shadow:
        if kind != 34 or base or not 0 < count <= 256 or words != 3 * count + 1:
            return None
        end = offset + 8 + 12 * count
        if end + 4 > limit or unpack_from('<I', data, end)[0] != 255:
            return None
    else:
        # Skipping the matrix push can leave one material and one texture for the next
        # draw. Accept only a single Easy strip command.
        runs = scenery_program.decode(data, offset, polygons - BASE)
        if not runs or len(runs) != 1:
            return None
    stride = 4 * scenery_program.VERTEX_STRIDE[kind]
    axes = tuple(zip(*(unpack_from('<3f', data, offset + 8 + stride * i)
                       for i in range(count))))
    if not all(isfinite(x) for axis in axes for x in axis):
        return None
    spread = hypot(*(max(map(abs, axis)) for axis in axes))
    return Sphere((0, 0, 0), 0, spread)


def model_bound(data, address, shadow, scaled=False, *, object_draw=False):
    """Bound one leaf by its vertices or collect every tested sphere.
    Only top-level siblings scale their radii, even below a scaled placement."""
    limit = min(len(data), LIMIT)
    box = shadow or object_draw
    pending = [(address, (), 0)]
    seen = set()
    spheres = []
    while pending:
        address, parents, depth = pending.pop()
        node = address - BASE
        if (node & 3 or not 0 <= node <= limit - 52 or node in seen or
                len(seen) >= 256 or depth > 8):
            return None
        seen.add(node)
        flags, mesh, child, sibling = unpack_from('<II36xII', data, node)
        if flags & ~31 or (box and (flags != 0x17 or child or sibling)):
            return None
        transforms = parents
        if flags & 7 != 7:
            pos = (0, 0, 0) if flags & 1 else unpack_from('<3f', data, node + 8)
            turn = (0, 0, 0) if flags & 2 else unpack_from('<3i', data, node + 20)
            scale = (1, 1, 1) if flags & 4 else unpack_from('<3f', data, node + 32)
            if not all(abs(x) < 16384 for x in pos) or not all(abs(x) <= 256 for x in scale):
                return None
            transforms = ((pos, turn, scale), *parents)
        if sibling:
            pending.append((sibling, parents, depth))
        if child and not flags & 16:
            pending.append((child, transforms, depth + 1))
        if flags & 8 or not mesh:
            continue
        mesh -= BASE
        if mesh & 3 or not 0 <= mesh <= limit - 24:
            return None
        if box:
            sphere = mesh_box(data, mesh, limit, shadow)
            return (sphere,) if sphere else None
        x, y, z, radius = unpack_from('<4f', data, mesh + 8)
        if not 0 <= radius <= 16384 or not all(abs(v) < 16384 for v in (x, y, z)):
            return None
        # A unit transform still makes its child a lower joint.
        sphere = Sphere((x, y, z), radius, scaled=scaled and depth == 0)
        for t in transforms:
            sphere = transform(sphere, *t)
        spheres.append(sphere)
    return tuple(spheres) or None


def blocks(items):
    """Keep order, ending a run when the next placement is too far away
    or needs a different visibility test."""
    start = 0
    while start < len(items):
        origin, sphere = items[start]
        span = SPHERE_SPAN if sphere else RANGE_SPAN
        end = start + 1
        while end < min(len(items), start + MAX_RUN):
            pos, other = items[end]
            if (other is None) != (sphere is None) or dist(origin, pos) > span:
                break
            end += 1
        run = items[start:end]
        spheres = [s for _, group in run for s in group] if sphere else []
        points = [s.center for s in spheres] or [p for p, _ in run]
        center = tuple(round((min(axis) + max(axis)) / 2) for axis in zip(*points))
        reach = ceil(max(dist(p, center) for p, _ in run))
        spread, radius = NO_SPHERE, 0
        if spheres:
            spread = ceil(max(dist(s.center, center) + s.spread for s in spheres))
            radius = ceil(max(s.radius for s in spheres))
        # A distant pivot can lie outside the byte range. The cone test
        # still applies when the run has to forgo its origin test.
        yield (*center, min(reach, 255), end - start, min(spread, NO_SPHERE), radius)
        start = end


def bake_row(data, key, cell, address, uses, bounds):
    scaled = key in SCALED
    size = 40 if scaled else 28
    limit = min(len(data), PLACEMENT_END)
    offset = address - BASE
    pos = offset
    items = []
    placements = []
    checksum = 2166136261
    while pos % 4 == 0 and 0 <= pos <= limit - 4:
        index, = unpack_from('<i', data, pos)
        if index < -1:
            break
        if pos + size > limit or len(items) >= MAX_ROW:
            return None
        for value, in iter_unpack('<I', data[pos:pos+size]):
            checksum = ((checksum ^ value) * 16777619) & 0xffffffff
        point = unpack_from('<3f', data, pos + 4)
        scales = unpack_from('<3f', data, pos + 28) if scaled else (1, 1, 1)
        if not all(abs(x) < 16384 for x in point) or not all(abs(x) <= 256 for x in scales):
            return None
        turn = unpack_from('<3i', data, pos + 16)
        if key not in SHADOWS:
            if index == -1:
                placements.append(0xffff)
            elif not 0 <= index < 512 or index not in bounds:
                return None
            else:
                rotation = 2 if turn[0] or turn[2] else int(turn[1] != 0)
                stretch = scales != (1, 1, 1)
                placements.append(index | (rotation << 9) | (stretch << 11))
        sphere = bounds.get(index)
        if sphere:
            sphere = tuple(transform(s, point, turn, scales) for s in sphere)
            if any(max(*map(abs, s.center), s.radius, s.spread) > 16384 for s in sphere):
                sphere = None
        items.append((point, sphere))
        pos += size + 12
    else:
        return None
    if not items or (len(items) == 1 and key in SHADOWS):
        return None
    # Grind Square's group 1 object always visits its complete model.
    runs = () if key == (6, 1) else tuple(blocks(items))
    return Row(GROUPS.index(key), cell, offset, checksum, len(items), uses, runs, tuple(placements))


def overrides(image, stage, entries, cells):
    """Read mission-selected group 2 rows. Each cell has at most two variants."""
    if stage == 2:
        # In placements.c the split IDs immediately follow the last cell table.
        last = entries['stage2_group4_cells']
        start = last.address + last.size - content.LOAD_ADDRESS
        if not 0 <= start <= len(image) - 21 * 4:
            raise ValueError('truncated Kogane split directory')
        splits = unpack_from('<21I', image, start)
        if splits[:7] != (22, 37, 54, 55, 63, 66, 111):
            raise ValueError('unexpected Kogane split cells')
        for cell, a, b in zip(splits[:7], splits[7:14], splits[14:]):
            if cells[cell] not in (a, b):
                raise ValueError(f'unrecognized Kogane row at cell {cell}')
            other = b if cells[cell] == a else a
            if other and other != cells[cell]:
                yield cell, other
    elif stage in (3, 5):
        # The override directory stores the original pointer alongside each
        # replacement. Identify it by all cell IDs and original addresses.
        ids = (5, 39, 11, 13, 22, 23) if stage == 3 else (20, 23, 29, 41)
        marker = pack('<II', 0, ids[0])
        start = image.find(marker)
        while 0 <= start <= len(image) - 16 * len(ids):
            records = [unpack_from('<4I', image, start + 16 * i) for i in range(len(ids))]
            if all((active, cell, original) == (0, target, cells[target])
                   for target, (active, cell, _, original) in zip(ids, records)):
                for _, cell, replacement, _ in records:
                    yield cell, replacement
                return
            start = image.find(marker, start + 1)
        raise ValueError(f'cannot find stage {stage} override directory')


def collect(image: bytes, data: bytes, stage: int, *, report=False) -> list[Row]:
    if stage not in (1, 2, 3, 5, 6):
        return []
    tables = {}
    entries = {e.name: e for e in stage_entries() if e.name.startswith(f'stage{stage}_')}
    for entry in entries.values():
        if entry.name.endswith(('_cells', '_models', '_visible')):
            tables[entry.name] = unpack_from(f'<{entry.count}I', image, entry.address - content.LOAD_ADDRESS)
    views = Counter(tables[f'stage{stage}_visible'])
    rows = []
    for key in GROUPS:
        if key[0] != stage:
            continue
        group = key[1]
        prefix = f'stage{stage}_group{4 if key == (5, 3) else group}'
        models = tables[prefix + '_models']
        lod = tables.get(prefix + '_lod_models', models)
        if len(models) != len(lod):
            raise ValueError(f'mismatched model table lengths for {prefix}')
        bounds = {}
        for i, (near, far) in enumerate(zip(models, lod)):
            if any(m & 3 or not BASE <= m <= BASE + min(LIMIT, len(data)) - 52 for m in (near, far)):
                continue
            bounds[i] = None
            if key == (6, 1):
                continue
            pair = [model_bound(data, model, key in SHADOWS, key in SCALED,
                                object_draw=key == (2, 2))
                    for model in (near, far)]
            if all(pair):
                bounds[i] = pair[0] if near == far else pair[0] + pair[1]
        cells = tables[f'stage{stage}_group{group}_cells']
        sources = list(enumerate(cells))
        if group == 2:
            sources.extend(overrides(image, stage, entries, cells))
        for cell, address in sources:
            if address:
                row = bake_row(data, key, cell, address, views[cell] + 1, bounds)
                if row:
                    rows.append(row)
                elif report and key not in SHADOWS:
                    offset = address - BASE
                    if not 0 <= offset <= len(data) - 4 or unpack_from('<i', data, offset)[0] >= -1:
                        print(f'Original placement loop for stage {stage} group {group} '
                              f'cell {cell} at {offset:#x} (unsupported row)')
    return rows


def write(include: Path, cells, budget: int, *, report=False) -> int:
    """Emit a direct cell index and a contiguous sequence of runs per row."""
    groups = [[] for _ in GROUPS]
    size = 4 * len(groups)
    chosen = []
    for row in sorted(cells, key=lambda r: -r.uses * r.count / r.size):
        slots = groups[row.group]
        extra = max(0, row.cell + 1 - len(slots))
        cost = 2 * extra + row.size
        if size + cost > budget:
            if report:
                stage, group = GROUPS[row.group]
                print(f'Original placement loop for stage {stage} group {group} '
                      f'cell {row.cell} at {row.address:#x} (row budget)')
            continue
        slots.extend([0] * extra)
        chosen.append(row)
        size += cost
    if report:
        for stage in sorted({GROUPS[row.group][0] for row in cells}):
            active = [row for row in chosen if GROUPS[row.group][0] == stage]
            direct = sum(len(row.placements) for row in active)
            shadow = sum(row.count for row in active if GROUPS[row.group] in SHADOWS)
            print(f'Stage {stage}   {len(active):3} planned rows   '
                  f'{direct:4} direct slots   {shadow:4} shadow slots')
    runs, rows, placements = [], [], []
    for row in sorted(chosen, key=lambda r: (r.group, r.cell)):
        slots = groups[row.group]
        alternate = slots[row.cell]
        slots[row.cell] = len(rows) + 1
        first = len(placements) + 1 if row.placements else 0
        rows.append(f'    {{0x{row.address:x}, 0x{row.checksum:08x}U, {len(runs)}, '
                    f'{row.count}, {len(row.blocks)}, {first}, {alternate}}},')
        placements.extend(row.placements)
        runs.extend('    {' + ', '.join(map(str, block)) + '},' for block in row.blocks)
    slots, directory = [], []
    for group in groups:
        directory.append(f'    {{{len(slots)}, {len(group)}}},')
        slots.extend(group)
    lines = ['static const CellGroup cell_groups[SCENERY_GROUPS] = {', *directory, '};',
             'static const uint16_t cell_slots[] = {']
    for i in range(0, len(slots), 24):
        lines.append('    ' + ', '.join(map(str, slots[i:i+24])) + ',')
    if not slots:
        lines.append('    0,')
    lines.extend(['};', 'static const uint16_t cell_placements[] = {'])
    for i in range(0, len(placements), 16):
        lines.append('    ' + ', '.join(map(str, placements[i:i+16])) + ',')
    if not placements:
        lines.append('    0,')
    lines.extend(['};', 'static const CellRow cell_rows[] = {', *(rows or ['    {0},']),
                  '};', 'static const CellBlock cell_blocks[] = {', *(runs or ['    {0},']), '};'])
    output = '\n'.join(lines) + '\n'
    path = include/'cells.inc'
    if not path.exists() or path.read_text() != output:
        include.mkdir(parents=True, exist_ok=True)
        with TemporaryDirectory(dir=include) as folder:
            temp = Path(folder)/path.name
            temp.write_text(output)
            temp.replace(path)
    return size if rows else 0
