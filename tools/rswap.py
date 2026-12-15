"""Exchange R1 and R2 in a single CodeWarrior R11b SH-4 function.

The compiler assigns these two scratch registers in the opposite order in
the units below. Work on its relocatable object so switch tables, literal
pools and debug information stay in place. Apply once, before linking.
"""
from pathlib import Path
from struct import pack_into, unpack_from

import sh_elf


SOURCES = frozenset(map(Path, (
    'src/enemy/helicopter/draw_helicopter_trail.c',
    'src/menu/draw_pause_map.c',
    'src/menu/draw_results.c',
    'src/menu/stage_map_init.c',
    'src/motion/write_angle_mix.c',
    'src/motion/write_short_mix.c',
    'src/system/jpeg_decode.c',
)))

# Bit positions of the general-purpose register fields. A field at the same
# position can also be a displacement, an opcode extension or an FPU register.
RN, RM = 8, 4
CONDITIONAL = (0x89, 0x8b, 0x8d, 0x8f)
RTS, JSR, JMP = 0x000b, 0x400b, 0x402b


def registers(op):
    """Decode only the SH-4 instruction formats used by these units."""
    group, sub = op >> 12, op & 0xf
    if (group in (1, 5, 6) or (group == 2 and sub != 3)
            or (group == 3 and sub not in (1, 9))
            or (group == 0 and sub in (4, 5, 6, 7, 0xc, 0xd, 0xe, 0xf))
            or (group == 4 and sub in (0xc, 0xd, 0xf))):
        return RN, RM
    if group in (7, 9, 0xd, 0xe) or (op & 0xf0ff) == 0x005a:
        return RN,
    if group == 4 and (op & 0xff) in (0x00, 0x08, 0x0b, 0x11, 0x15, 0x18, 0x22, 0x26, 0x2b, 0x5a):
        return RN,
    if op >> 8 in (0x80, 0x81, 0x84, 0x85):
        return RM,
    if group == 0xf:
        # Memory FMOV encodes one integer address register. Indexed forms
        # also use R0 implicitly, so only the encoded field can change.
        if sub in (6, 8, 9):
            return RM,
        if sub in (7, 0xa, 0xb):
            return RN,
        if sub in (0, 1, 2, 3, 4, 5, 0xc, 0xe) or (sub == 0xd and (op & 0xff) <= 0x9d):
            return ()
    if (op in (0x0009, RTS) or group == 0xa or op >> 8 in CONDITIONAL
            or op >> 8 in (0x88, 0xc7, 0xc9, 0xcb)):
        return ()
    raise ValueError(f'unsupported SH-4 instruction {op:#06x}')


def has_delay_slot(op):
    return (op == RTS or (op & 0xf0ff) in (JSR, JMP)
            or op >> 12 == 0xa or op >> 8 in (0x8d, 0x8f))


def switch_cases(pc, word, relocs):
    """Derive the table extent from the compiler's two index comparisons."""
    # SUB bound,index / SHLL2 index / MOVA table,R0 / MOV.L @(R0,index),Rn / JMP @Rn.
    load = word(pc - 2)
    index = (load & 0xf0) << 4
    bound = word(pc - 8) & 0xf0
    mova = word(pc - 4)
    if ((load & 0xff0f) != ((word(pc) & 0xf00) | 0x000e) or mova >> 8 != 0xc7
            or word(pc - 6) != (0x4008 | index) or word(pc - 8) != (0x3008 | index | bound)):
        raise ValueError(f'unrecognized indirect jump at {pc:#x}')

    defaults = []

    def limit(end, upper):
        # For distant defaults R11b branches over a BRA and its delay slot.
        far = word(end - 2) == 0x0009 and word(end - 4) >> 12 == 0xa
        at = end - (10 if far else 6)
        branch = 0x89 if upper != far else 0x8b
        # CMP/GT or CMP/HI checks the upper bound, CMP/GE or CMP/HS the lower.
        compare = (0x3006 if upper else 0x3002) | index | bound
        value = word(at)
        if (word(at + 4) >> 8 != branch or (far and (word(at + 4) & 0xff) != 1)
                or (word(at + 2) & 0xfffe) != compare or (value & 0xf00) != bound << 4):
            raise ValueError(f'unrecognized switch bounds at {pc:#x}')
        if far:
            jump = word(end - 4)
            defaults.append(end + 2 * ((jump & 0x7ff) - (jump & 0x800)))
        else:
            jump = word(end - 2)
            defaults.append(end + 2 + 2 * ((jump & 0x7f) - (jump & 0x80)))
        if value >> 12 == 0xe:  # MOV #imm,Rm
            number = (value & 0x7f) - (value & 0x80)
        elif value >> 12 == 0xd:  # MOV.L @(disp,PC),Rm
            address = ((at + 4) & ~3) + (value & 0xff) * 4
            if address in relocs:
                raise ValueError('relocation in switch bound')
            number = word(address) | (word(address + 2) << 16)
        else:
            raise ValueError(f'nonconstant switch bound at {at:#x}')
        # MOV #imm sign-extends the byte. The compare determines how to
        # interpret that register, regardless of how its value was loaded.
        number &= 0xffffffff
        if word(at + 2) & 1 and number >= 0x80000000:
            number -= 1 << 32
        return at, number

    lower, first = limit(pc - 8, False)
    start, last = limit(lower, True)
    if any(start < target <= pc + 2 for target in defaults):
        raise ValueError('default branch bypasses switch bounds')
    count = last - first + 1
    if not 0 < count <= len(relocs):
        raise ValueError('invalid switch range')
    table = (pc & ~3) + (mova & 0xff) * 4
    for site in range(table, table + count * 4, 4):
        if site not in relocs or relocs[site][0] != '.text':
            raise ValueError(f'missing switch relocation at {site:#x}')
        yield relocs[site][1]


def instructions(text, relocs):
    """Walk the entry point, both sides of branches and relocated switch cases."""
    def word(pc):
        if pc & 1 or not 0 <= pc < len(text):
            raise ValueError(f'invalid .text offset {pc:#x}')
        return unpack_from('<H', text, pc)[0]

    if len(text) % 2 or any(p % 4 for p in relocs):
        raise ValueError('misaligned .text or relocation')
    pool = {p + i for p in relocs for i in (0, 2)}
    code, slots = set(), set()
    pending = [0]
    targets, dispatch = set(), set()

    def branch(target):
        targets.add(target)
        pending.append(target)

    while pending:
        pc = pending.pop()
        if pc in code:
            continue
        code.add(pc)
        op = word(pc)
        group, byte = op >> 12, op >> 8
        delayed = has_delay_slot(op)
        if delayed:
            slot = word(pc + 2)
            if (has_delay_slot(slot) or slot >> 8 in (0x89, 0x8b, 0xc7)
                    or slot >> 12 in (9, 0xd)):
                raise ValueError(f'unsafe delay slot at {pc + 2:#x}')
            slots.add(pc + 2)
        if op == RTS:
            continue
        if (op & 0xf0ff) == JMP:
            dispatch.update(range(pc - 6, pc + 2, 2))
            for target in switch_cases(pc, word, relocs):
                branch(target)
            continue
        if group == 0xa:  # BRA, signed 12-bit displacement in halfwords.
            branch(pc + 4 + 2 * ((op & 0x7ff) - (op & 0x800)))
            continue
        if byte in CONDITIONAL:
            branch(pc + 4 + 2 * ((op & 0x7f) - (op & 0x80)))
        if group == 9:  # MOV.W
            pool.add(pc + 4 + (op & 0xff) * 2)
        if group == 0xd or byte == 0xc7:  # MOV.L or MOVA
            address = ((pc + 4) & ~3) + (op & 0xff) * 4
            pool.update((address, address + 2))
        pending.append(pc + (4 if delayed else 2))

    # Check after the walk, including backward edges and all switch targets.
    if dispatch & targets or dispatch - code:
        raise ValueError('branch bypasses switch setup')
    if slots & code or pool & (code | slots):
        raise ValueError('overlapping branch targets, delay slots or literals')
    if any(p < 0 or p >= len(text) for p in pool):
        raise ValueError('literal outside .text')
    if any(name == '.text' and target not in code for name, target in relocs.values()):
        raise ValueError('local relocation outside reachable code')
    code.update(slots)
    for pc in range(0, len(text), 2):
        if pc not in code and pc not in pool and word(pc):
            raise ValueError(f'unclassified .text word at {pc:#x}')
    return code


def text_offset(data):
    rows = sh_elf.tables(data, 1)
    sections = [r for r in rows if r[0] == '.text' or r[2] & 4]
    if len(sections) != 1 or sections[0][:3] != ('.text', 1, 6):
        raise ValueError('expected a single executable .text section')
    # R11b places the section table after all section data. Reject aliases
    # before writing into the original ELF so metadata cannot change with it.
    start, size = sections[0][4:6]
    end = start + size
    if start < 52 or end > unpack_from('<I', data, 32)[0]:
        raise ValueError('.text overlaps ELF headers')
    for row in rows:
        if row[0] != '.text' and row[1] != 8 and row[5]:
            if row[4] < end and start < row[4] + row[5]:
                raise ValueError(f'.text overlaps {row[0]}')
    return start


def _rewrite(data):
    start = text_offset(data)
    obj = sh_elf.Object(data)
    if list(obj.exports.values()) != [('.text', 0)]:
        raise ValueError('expected a single function at the start of .text')
    section = obj.sections['.text']
    result = bytearray(data)
    count = 0
    for pc in sorted(instructions(section.data, section.relocs)):
        original = op = unpack_from('<H', section.data, pc)[0]
        for shift in registers(op):
            if ((op >> shift) & 0xf) in (1, 2):
                op ^= 3 << shift
        if op != original:
            pack_into('<H', result, start + pc, op)
            count += 1
    return bytes(result), count


def exchange(data):
    """Return an adjusted object. A second exchange restores the input."""
    return _rewrite(data)[0]


def apply(path):
    """Adjust a fresh compiler output in place and count changed instructions."""
    data, count = _rewrite(path.read_bytes())
    path.write_bytes(data)
    return count
