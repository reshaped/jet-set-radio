"""Read the Hitachi SHC/asmsh subset of SYSROF used here.

Section.linked resolves the object from its assigned addresses, imports
and fill byte. It needs no target image. See also tools/native.py.
"""
from dataclasses import dataclass, field
from struct import unpack_from


def records(data):
    at = 0
    run = bytearray()
    kind = None
    while at + 2 <= len(data):
        tag, size = data[at:at + 2]
        record = data[at:at + size]
        if size < 3 or size != len(record) or sum(record) % 256 != 255:
            raise ValueError(f'bad record at {at:#x}')
        if kind is not None and kind != tag & 127:
            raise ValueError(f'interrupted record run at {at:#x}')
        kind = tag & 127
        run.extend(record[2:-1])
        at += size
        if tag & 128 or kind == 0x1c:
            if tag == 255:
                if at != len(data) or run:
                    raise ValueError('trailing bytes')
                return
            yield kind, bytes(run)
            kind, run = None, bytearray()
    raise ValueError('missing object terminator')


@dataclass
class Section:
    size: int
    align: int
    code: bool
    data: bytearray = field(default_factory=bytearray)
    # offset -> (section name or external symbol, additional constant)
    relocs: dict = field(default_factory=dict)
    # Ranges with no text record, including .RES.W and trailing alignment.
    reserved: list = field(default_factory=list)

    def write(self, offset, block):
        if offset + len(block) > self.size or offset < len(self.data):
            raise ValueError('overlapping or oversized text')
        if offset > len(self.data):
            self.reserved.append((len(self.data), offset))
            self.data.extend(bytes(offset - len(self.data)))
        self.data.extend(block)

    def check_site(self, off):
        # Each relocation spans four bytes, even in byte-aligned exception data.
        if (off < 0 or off + 4 > len(self.data)
                or any(i in self.relocs for i in range(off - 3, off + 4))
                or any(start < off + 4 and off < end for start, end in self.reserved)):
            raise ValueError(f'invalid relocation site {off:#x}')

    def linked(self, addresses, fill=0):
        """Resolve section and import names using addresses and fill reserved
        ranges with fill. An uninitialized section emits no bytes.
        """
        if not self.data:
            return b''
        out = self.data.copy()
        if fill:
            for start, end in self.reserved:
                out[start:end] = bytes([fill]) * (end - start)
        for off, (name, addend) in self.relocs.items():
            value = addresses[name] + addend
            out[off:off + 4] = (value & 0xffffffff).to_bytes(4, 'little')
        return bytes(out)


def string(data, at):
    if at >= len(data):
        raise ValueError('missing name length')
    end = at + 1 + data[at]
    if end > len(data):
        raise ValueError('short name')
    return data[at + 1:end].decode('ascii'), end


def relocation_expression(expr, sections, imports):
    """Decode a section or import reference, optionally plus a 32-bit offset."""
    addend = 0
    if len(expr) == 11 and expr[-2:] == b'\x20\xff':
        # SYSROF uses postfix expressions. Ninja emits both operand orders.
        if expr[:2] == b'\x03\x04':
            constant, ref = expr[:6], expr[6:9]
        else:
            ref, constant = expr[:3], expr[3:9]
        if constant[:2] != b'\x03\x04':
            raise ValueError('unsupported relocation constant')
        addend = unpack_from('>I', constant, 2)[0]
    elif len(expr) == 4 and expr[-1] == 255:
        ref = expr[:3]
    else:
        raise ValueError('unsupported relocation expression')
    kind, index = unpack_from('>BH', ref)
    names = sections if kind == 0 else imports
    if kind not in (0, 2) or index >= len(names):
        raise ValueError('invalid relocation reference')
    return names[index], addend


class Object:
    def __init__(self, data):
        self.sections = {}
        self.exports = {}
        self.imports = []
        names = []
        current = None
        for kind, body in records(data):
            if kind in (0, 4, 6):
                continue
            if kind == 0x1a:
                index = int.from_bytes(body, 'big')
                if len(body) != 4 or index >= len(names):
                    raise ValueError('invalid section selector')
                current = self.sections[names[index]]
                continue
            if kind == 0x1c:
                if len(body) < 6 or (body[0] == 0xc0 and len(body) < 10):
                    raise ValueError('short text record')
                tag, off = unpack_from('>BI', body)
                if tag == 0x80:
                    repeat, at = 1, 5
                elif tag == 0xc0:
                    repeat, at = unpack_from('>I', body, 5)[0], 9
                else:
                    raise ValueError('unsupported text')
                if (not current or len(body) <= at or len(body) != at + body[at] + 1
                        or repeat * body[at] > current.size - off):
                    raise ValueError('invalid text length')
                if repeat and body[at]:
                    current.write(off, body[at + 1:] * repeat)
                continue
            if kind not in (8, 12, 20, 32):
                raise ValueError(f'unsupported record type {kind:#x}')
            i = 0
            while i < len(body):
                if kind == 8:
                    if i + 17 > len(body):
                        raise ValueError('short section definition')
                    size, align, attr = unpack_from('>IIB', body, i + 5)
                    name, i = string(body, i + 16)
                    # Limit each section to the Dreamcast's 16 MiB of main RAM.
                    if size > 16 * 1024 * 1024:
                        raise ValueError(f'oversized section {name}')
                    if not align or align & (align - 1) or name in names:
                        raise ValueError(f'invalid section {name}')
                    names.append(name)
                    self.sections[name] = Section(size, align, not attr & 16)
                elif kind == 12:
                    if body[i] != 0xc0:
                        raise ValueError('unsupported import')
                    name, i = string(body, i + 1)
                    self.imports.append(name)
                elif kind == 20:
                    if i + 8 > len(body):
                        raise ValueError('short export')
                    index, attr, value = unpack_from('>HBI', body, i)
                    name, i = string(body, i + 7)
                    if index >= len(names) or value > self.sections[names[index]].size:
                        raise ValueError(f'invalid section for {name}')
                    if attr & 64 or name in self.exports:
                        raise ValueError(f'absolute or duplicate export {name}')
                    self.exports[name] = names[index], value
                else:  # relocation
                    if i + 14 > len(body):
                        raise ValueError('short relocation')
                    tag, off = unpack_from('>BI', body, i)
                    if (tag not in (0x34, 0x35)
                            or body[i + 5:i + 13] != bytes.fromhex('1808100808080008')):
                        raise ValueError('unsupported relocation')
                    end = i + 14 + body[i + 13]
                    if end > len(body):
                        raise ValueError('short relocation expression')
                    name, add = relocation_expression(body[i + 14:end], names, self.imports)
                    if not current:
                        raise ValueError('invalid relocation site')
                    current.check_site(off)
                    if tag == 0x34:
                        add += int.from_bytes(current.data[off:off + 4], 'little')
                    current.relocs[off] = name, add
                    i = end
        if not self.sections or self.sections.keys() & set(self.imports):
            raise ValueError('missing sections or ambiguous symbol')
        for section in self.sections.values():
            if section.data and len(section.data) != section.size:
                section.write(section.size, b'')


def library_member(archive, offset, module):
    """Extract exactly one SYSROF object at a known librarian record offset."""
    if offset < 0 or archive[offset:offset+1] != b'\x80':
        raise ValueError(f'{module}: no SYSROF header at {offset:#x}')
    end = offset
    while end + 2 <= len(archive):
        kind, size = archive[end:end+2]
        if kind == 0x80 and end != offset:
            break
        if size < 3 or end + size > len(archive):
            break
        end += size
        if kind == 255:
            data = archive[offset:end]
            # Check the record chain and the format-0200 module name.
            # The archive header may append one underscore.
            headers = [body for tag, body in records(data) if tag == 4]
            if (len(headers) != 1 or len(headers[0]) <= 28 or
                    string(headers[0], 28)[0] not in (module, module + '_')):
                raise ValueError(f'{module}: unexpected module at {offset:#x}')
            return data
    raise ValueError(f'{module}: truncated library member at {offset:#x}')
