"""Compile fixed Ninja polygon lists into one byte per strip chunk."""
from __future__ import annotations

from collections import Counter
from dataclasses import dataclass
from struct import error, unpack_from


LIMIT = 0x2a0000  # stage_buffer up to ZONE_TEXTURE_BUFFER
STAGES = 7
RUN_POINTS = 5 * 256  # complete blocks in the shifted projection buffer
PROGRAM_BYTES = 2 * (1 << 12)
VERTEX_STRIDE = {34: 3, 35: 4, 41: 6, 42: 7}
TEXTURE = 8
MATERIAL_WORDS = {16 + mask: 2 * bin(mask).count('1') for mask in range(1, 8)}
PLAIN = 64
UVN = 65
END = 255
ENV_MAP = 0x40
RESERVED = 0x80

# The low nibble skips a whole material in halfwords. The draw still
# reads the material, texture, flags and UVs from the live polygon list.
HAS_TEXTURE = 0x10
ALL_QUADS = 0x20
RUN_PLAIN = 0x40
LAST = 0x80


@dataclass(frozen=True)
class Run:
    offset: int  # byte offset of the strip header in stage_buffer
    flags: int
    strips: tuple[tuple[int, ...], ...]
    op: int


def decode(data: bytes, vertex_offset: int, polygon_offset: int) -> tuple[Run, ...] | None:
    """Accept a single zero-base vertex chunk and a complete CS or UVN list.
    Each run can set one material and one texture, in that order."""
    if min(vertex_offset, polygon_offset) < 0 or (vertex_offset | polygon_offset) & 3:
        return None
    data = memoryview(data)[:LIMIT]
    try:
        kind, words, base, count = unpack_from('<4H', data, vertex_offset)
        stride = VERTEX_STRIDE.get(kind)
        if not stride or base or not 1 <= count <= RUN_POINTS or words != 1 + count * stride:
            return None
        vertex_end = vertex_offset + 4 * (words + 2)
        if unpack_from('<I', data, vertex_end - 4)[0] != END:
            return None

        runs = []
        cursor = polygon_offset
        while True:
            op = 0
            head, = unpack_from('<H', data, cursor)
            material = MATERIAL_WORDS.get(head & 255)
            if material:
                if unpack_from('<H', data, cursor + 2)[0] != material:
                    return None
                op = 2 + material
                cursor += 2 * op
                head, = unpack_from('<H', data, cursor)
            if head & 255 == TEXTURE:
                op |= HAS_TEXTURE
                cursor += 4
                head, = unpack_from('<H', data, cursor)
            kind, flags = head & 255, head >> 8
            if kind not in (PLAIN, UVN) or flags & (ENV_MAP | RESERVED):
                return None
            step = 2 if kind == PLAIN else 6

            offset = cursor
            words, number = unpack_from('<HH', data, offset + 2)
            end = offset + 4 + 2 * words
            if not 0 < number < 0x4000 or end > len(data) or end & 3:
                return None
            cursor += 6
            strips = []
            for _ in range(number):
                length = abs(unpack_from('<h', data, cursor)[0])
                cursor += 2
                if length < 3 or cursor + step * length > end:
                    return None
                indices = tuple(unpack_from('<H', data, cursor + step * i)[0] for i in range(length))
                if max(indices) >= count:
                    return None
                strips.append(indices)
                cursor += step * length
            if cursor != end and (cursor + 2 != end or unpack_from('<H', data, cursor)[0]):
                return None
            if kind == PLAIN:
                op |= RUN_PLAIN
            elif all(len(strip) == 4 for strip in strips):
                op |= ALL_QUADS
            cursor = end
            if unpack_from('<H', data, cursor)[0] == END:
                op |= LAST
            runs.append(Run(offset, flags, tuple(strips), op))
            if op & LAST:
                if polygon_offset < vertex_end and cursor + 2 > vertex_offset:
                    return None
                return tuple(runs)
    except error:
        # An incomplete header or missing terminator leaves the list to Ninja.
        return None


def programs(stage: int, data: bytes, pairs: Counter[tuple[int, int]]):
    """A shared polygon list must be valid against every vertex list it uses."""
    if not 1 <= stage <= STAGES:
        raise ValueError(f'unknown stage {stage}')
    candidates = {}
    for vertex, polygon in pairs:
        if polygon in candidates and candidates[polygon] is None:
            continue
        runs = decode(data, vertex, polygon)
        candidates[polygon] = bytes(run.op for run in runs) if runs else None
    for polygon, program in sorted(candidates.items()):
        if program:
            yield polygon, program


def emit(programs_by_stage: dict[int, list[tuple[int, bytes]]]) -> tuple[list[str], int]:
    """Pack each aligned list address and its program offset into one word."""
    recipes = {code for entries in programs_by_stage.values() for _, code in entries}
    stream = bytearray()
    starts = {}
    # Keys store halfword offsets. LAST forces a shorter match to end at the same
    # command. Each even byte offset can start a recipe.
    for code in sorted(recipes, key=lambda item: (-len(item), item)):
        if code in starts:
            continue
        start = len(stream) + len(stream) % 2
        if start + len(code) > PROGRAM_BYTES:
            continue  # any unindexed list keeps its ordinary draw path
        if start != len(stream):
            stream.append(0)
        stream.extend(code)
        for i in range(0, len(code), 2):
            suffix = code[i:]
            if suffix in recipes:
                starts.setdefault(suffix, (start + i) // 2)

    keys = []
    stages = []
    for stage, entries in sorted(programs_by_stage.items()):
        if not 1 <= stage <= STAGES:
            raise ValueError(f'unknown stage {stage}')
        first = len(keys)
        for offset, code in sorted(entries):
            if offset & 3 or not 0 <= offset < LIMIT:
                raise ValueError(f'invalid polygon offset {offset:#x}')
            if code in starts:
                keys.append((offset << 10) | starts[code])
        if len(keys) > first:
            stages.append(f'    [{stage - 1}] = {{draw_keys + {first}, {len(keys) - first}}},')

    lines = ['static const uint8_t draw_programs[] = {']
    for i in range(0, len(stream), 16):
        lines.append('    ' + ', '.join(f'0x{op:02x}' for op in stream[i:i+16]) + ',')
    if not keys:
        lines.append('    0,')
    lines.append('};')
    lines.append('static const uint32_t draw_keys[] = {')
    lines.extend(f'    0x{key:08x}U,' for key in keys or [0])
    lines.append('};')
    lines.append(f'static const BakedProgramIndex draw_stages[{STAGES}] = {{')
    lines.extend(stages or ['    {draw_keys, 0},'])
    lines.append('};')
    return lines, (len(stream) + 4 * len(keys) + 8 * STAGES if keys else 0)
