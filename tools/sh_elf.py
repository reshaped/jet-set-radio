"""ELF32 little-endian SuperH objects from CodeWarrior, plus an ld cross-check."""
import os
from pathlib import Path
from struct import unpack_from
import subprocess

from rof import Section


def tables(data, kind):
    if len(data) < 52 or data[:7] != b'\x7fELF\1\1\1' or unpack_from('<HH', data, 16) != (kind, 42):
        raise ValueError('expected little-endian SH ELF')
    offset = unpack_from('<I', data, 32)[0]
    entsize, n, strings = unpack_from('<HHH', data, 46)
    if entsize != 40 or not 0 < strings < n or offset + n * 40 > len(data):
        raise ValueError('bad section header table')
    rows = [unpack_from('<10I', data, offset + i * 40) for i in range(n)]
    strs = contents(data, rows[strings])
    return [(name(strs, r[0]), *r[1:]) for r in rows]


def name(strings, index):
    return strings[index:strings.index(0, index)].decode('ascii')


def contents(data, row):
    start, size = row[4:6]
    if start + size > len(data):
        raise ValueError('short ELF section')
    return data[start:start + size]


class Object:
    def __init__(self, data):
        self.sections = {}
        self.imports = []
        self.exports = {}
        rows = tables(data, 1)
        # CodeWarrior emits one .text section for each function. Compute
        # input offsets before reading symbols (the symtab can come first).
        offsets = {}
        modes = {}
        for i, row in enumerate(rows):
            label, kind, flags, _, _, size, _, _, align, _ = row
            if not flags & 2:
                continue
            # ELF allows zero and one for a section with no alignment constraint.
            align = align or 1
            if kind not in (1, 8) or align & (align - 1):
                raise ValueError(f'unsupported section {label}')
            if modes.setdefault(label, (kind, flags)) != (kind, flags):
                raise ValueError(f'conflicting section attributes for {label}')
            sec = self.sections.setdefault(label, Section(0, align, bool(flags & 4)))
            sec.align = max(sec.align, align)
            start = offsets[i] = (sec.size + align - 1) & -align
            sec.size = start + size
            if kind != 8:
                sec.write(start, contents(data, row))
        # R9 -g emits multiple non-allocated .debug and .line sections.
        # Keep their symbol indices so .text relocations still address the
        # original symbol table, but never link metadata into the image.
        debug = {i for i, row in enumerate(rows) if row[0] in ('.debug', '.line')
                 and row[1] == 1 and i not in offsets}
        symtabs = {}
        for i, row in enumerate(rows):
            _, kind, _, _, _, size, link, _, _, step = row
            if kind != 2:
                continue
            if step != 16 or size % step or link >= len(rows):
                raise ValueError('malformed symbol table')
            strings = contents(data, rows[link])
            symbols = symtabs[i] = []
            raw = contents(data, row)
            for off in range(0, size, step):
                at, value, length, info, _, index = unpack_from('<IIIBBH', raw, off)
                symbol = name(strings, at)
                if index == 0:
                    if symbol:
                        if info >> 4 != 1:
                            raise ValueError(f'unsupported import binding for {symbol}')
                        self.imports.append(symbol)
                    symbols.append((symbol, 0))
                elif index == 0xfff1 and info == 4 and not (value or length):
                    # mwasmshx emits a local STT_FILE symbol with SHN_ABS.
                    symbols.append(None)
                elif index in debug and info == 3:  # local STT_SECTION
                    symbols.append(None)
                elif index in offsets:
                    if value > rows[index][5]:
                        raise ValueError(f'symbol outside input section: {symbol}')
                    value += offsets[index]
                    section = rows[index][0]
                    if info >> 4:
                        if symbol in self.exports or info >> 4 != 1:
                            raise ValueError(f'unsupported binding for {symbol}')
                        self.exports[symbol] = (section, value)
                    symbols.append((section, value))
                else:
                    raise ValueError(f'unsupported section index {index}')
        for row in rows:
            if row[1] == 9:
                raise ValueError('expected explicit SH relocation addends')
            if row[1] != 4:
                continue
            if row[7] in debug:
                continue
            if row[7] not in offsets or row[6] not in symtabs:
                raise ValueError('invalid relocation section index')
            section = self.sections[rows[row[7]][0]]
            if row[9] != 12 or row[5] % 12:
                raise ValueError('malformed relocation table')
            raw = contents(data, row)
            for i in range(0, len(raw), 12):
                off, info, add = unpack_from('<IIi', raw, i)
                off += offsets[row[7]]
                if (info & 255 != 1 or off + 4 > offsets[row[7]] + rows[row[7]][5]
                        or info >> 8 >= len(symtabs[row[6]])):
                    raise ValueError(f'unsupported or invalid relocation at {off:#x}')
                section.check_site(off)
                if any(section.data[off:off + 4]):
                    raise ValueError('expected an empty CodeWarrior DIR32 slot')
                target = symtabs[row[6]][info >> 8]
                if target is None:
                    raise ValueError('relocation against a file symbol or debug section')
                key, delta = target
                section.relocs[off] = key, delta + add


def for_binutils(data):
    """Translate CodeWarrior DIR32 addends to GNU SuperH's in-place form.

    Both tools use SHT_RELA. SH BFD reads the addend from the destination
    word, while CodeWarrior puts it in r_addend and leaves the word zero.
    Only move the addend. Symbol values and section bases are up to ld.
    """
    rows = tables(data, 1)
    result = bytearray(data)
    for row in rows:
        if row[1] != 4:
            continue
        if row[7] >= len(rows):
            raise ValueError('invalid relocation target')
        target = rows[row[7]]
        if target[0] in ('.debug', '.line') and not target[2] & 2:
            continue
        if row[9] != 12 or row[5] % 12 or target[1] != 1:
            raise ValueError('unexpected SH relocation section')
        raw = contents(data, row)
        for i in range(0, len(raw), 12):
            off, info, addend = unpack_from('<IIi', raw, i)
            if info & 255 != 1 or off + 4 > target[5]:
                raise ValueError('invalid SH DIR32 relocation')
            pos = target[4] + off
            if result[pos:pos+4] != bytes(4):
                raise ValueError('expected an empty CodeWarrior DIR32 slot')
            if addend:
                result[pos:pos+4] = raw[i+8:i+12]
                at = row[4] + i + 8
                result[at:at+4] = bytes(4)
    return result


def native_link(obj, starts, imports, folder):
    """Independently resolve the object symbols and sections with GNU ld."""
    folder.mkdir(parents=True, exist_ok=True)
    converted = folder/'bfd.o'
    converted.write_bytes(for_binutils(obj.read_bytes()))
    script = folder/'link.ld'
    output = folder/'link.elf'
    lines = [f'{n} = 0x{v:x};' for n, v in imports.items()]
    # In the PAL selector, code and writable tables can share a linker page.
    # Keep each section in its own load segment to preserve its permissions.
    lines.append('PHDRS {')
    lines.extend(f'  segment{i} PT_LOAD;' for i in range(len(starts)))
    lines.extend(['}', 'SECTIONS {'])
    lines.extend(f'  {n} 0x{v:x} : {{ *({n}) }} :segment{i}'
                 for i, (n, v) in enumerate(starts.items()))
    script.write_text('\n'.join([*lines, '}', '']))
    local = Path('local/cross/usr')
    linker = os.getenv('SH_LD', str(local/'bin/sh4-linux-gnu-ld') if local.exists() else 'sh4-linux-gnu-ld')
    env = os.environ.copy()
    if local.exists() and 'SH_LD' not in env:
        env['LD_LIBRARY_PATH'] = str(local/'lib/x86_64-linux-gnu')
    subprocess.run([linker, '-EL', '--fatal-warnings', '-T', script, '-o', output, converted],
                   env=env, check=True, timeout=30)
    elf = output.read_bytes()
    result = {}
    for row in tables(elf, 2):
        if row[2] & 2 and row[1] == 1:
            result.update(enumerate(contents(elf, row), row[3]))
    return result
