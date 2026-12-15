"""Turn embedded assets in the selected game program into C initializers."""
from __future__ import annotations
import argparse
from dataclasses import dataclass
from math import isfinite
from pathlib import Path
import re
from struct import Struct
from tempfile import TemporaryDirectory

import disc


MANIFEST = Path(__file__).resolve().parents[1] / 'config/content.txt'
LOAD_ADDRESS = 0x8c010000
DATA_RANGES = {
    ('us', '1ST_READ.BIN'): (0x8c104540, 0x8c21c200),
    ('jp', '1ST_READ.BIN'): (0x8c105c20, 0x8c215ac8),
    ('eu', 'JET.BIN'): (0x8c105300, 0x8c21da28),
    ('eu', 'JET_PAL.BIN'): (0x8c105760, 0x8c21dec0),
}

# The executable points into the buffers used by the AFS loader. Enemy
# pointers start in the first slot and are rebased when a bank moves.
# Pedestrians have a fixed area at the end of the same buffer.
BUFFERS = {'stage_buffer': 0x8cb00000, 'enemy_buffer': 0x8ca00000}
STAGE = ('stage_buffer', 0, 0x2e0000)
ENEMY = ('enemy_buffer', 0, 0x31000)
PEDESTRIANS = ('enemy_buffer', 0xd0000, 0x100000)
ASSET_POINTERS = {
    'stage_model': (STAGE, 'Model *'),
    'stage_collision': (STAGE, 'CollisionModel *'),
    'stage_track': (STAGE, 'KeyMotion *'),
    'stage_volume': (STAGE, 'FollowShape *'),
    'stage_uv': (STAGE, 'UvAnimation *'),
    'placement_row': (STAGE, 'Placement *'),
    'placement_list': (STAGE, 'Placement **'),
    'object_list': (STAGE, 'StageObjectPlacement **'),
    'scaled_row': (STAGE, 'ScaledPlacement *'),
    'stage2_row': (STAGE, 'Stage2Placement *'),
    'stage3_row': (STAGE, 'Stage3Placement *'),
    'stage3_list': (STAGE, 'Stage3Placement **'),
    'task_row': (STAGE, 'TaskPlacement *'),
    'enemy_model': (ENEMY, 'Model *'),
    'enemy_motion': (ENEMY, 'Motion *'),
    'pedestrian_model': (PEDESTRIANS, 'Model *'),
    'pedestrian_motion': (PEDESTRIANS, 'Motion *'),
}

FORMATS = {
    **dict.fromkeys(ASSET_POINTERS, Struct('<I')),
    'i32': Struct('<i'),
    'cells': Struct('<i'),
    'u32': Struct('<I'),
    'u16': Struct('<H'),
    'u8': Struct('<B'),
    'f32': Struct('<f'),
    'text': Struct('<B'),
    'icon_row': Struct('<16B'),
    'lcd': Struct('<192B'),
    'light': Struct('<8f'),
    'color': Struct('<6I3f'),
    'object_light': Struct('<3f2I2f'),
    'object_direction': Struct('<3f2I'),
    'scroll': Struct('<2f2i'),
    'motion': Struct('<3iI'),
    'action_pair': Struct('<' + 'if2ififI' * 2),
    'event': Struct('<iI52sii'),
    'quad': Struct('<I19f'),
    'plane': Struct('<24f4i'),
    'vector': Struct('<3f'),
    'vector_row3': Struct('<9f'),
    'sphere': Struct('<4f'),
    'region': Struct('<I42f2iI3fi3fi'),
    'volume': Struct('<36f'),
    'ambient_source': Struct('<2i4f'),
    'song': Struct('<30s30s'),
    'stream_file': Struct('<2i16s'),
    'clip': Struct('<iI'),
    'playlist': Struct('<Iii'),
    'transition_step': Struct('<2i'),
    'transition_pair': Struct('<4i'),
    'transition_row5': Struct('<10i'),
    'replay_script': Struct('<18i'),
    'archive_read_pair': Struct('<2iI5i2iI5i'),
    'graffiti_gesture': Struct('<7i'),
    'graffiti_sequence_row': Struct('<28i'),
    'camera': Struct('<6f2i2f6f'),
    'camera_obj': Struct('<6f2i2f6f'),
    'sprite': Struct('<2h4f2h2f4I4f'),
    'u32_4': Struct('<4I'),
    'u8_4': Struct('<4B'),
    'u8_28': Struct('<28B'),
    'f32_4': Struct('<4f'),
    'u32_15': Struct('<15I'),
    'hit_settings': Struct('<3i12f2I2if2if2if3fi3fifif2i3f2i4f2i5f4if3f'),
    'hit_stats': Struct('<4i3fi10i10f' + 'if' * 4 + 'f3i2f6ffIf5fi3fifi3fif3i3f' + '15f2I' * 5),
}

SINGLE_OBJECT = frozenset({'plane', 'sphere', 'camera_obj', 'hit_settings'})


@dataclass(frozen=True)
class Entry:
    name: str
    address: int
    count: int
    kind: str
    strings: int = 0

    @property
    def size(self):
        return self.count * FORMATS[self.kind].size

    def check(self, start, limit):
        if self.kind == 'text' and not 1 <= self.strings <= self.count:
            raise ValueError('invalid string count')
        if self.count <= 0 or (self.kind in SINGLE_OBJECT and self.count != 1):
            raise ValueError('invalid record count')
        if self.address < start or self.address + self.size > limit:
            raise ValueError('overlap, out of order or outside game data')


def entries(path=MANIFEST, *, program=None):
    """Read disjoint, address-ordered spans of the program's data segment."""
    release = disc.RELEASE
    program = program or release.game
    if (release.region, program) not in DATA_RANGES:
        raise ValueError(f'{program} is not a game program for {release.label}')
    seen = set()
    end, limit = DATA_RANGES['us', disc.BOOT]
    result = []
    for number, line in enumerate(path.read_text().splitlines(), 1):
        fields = line.partition('#')[0].split()
        if not fields:
            continue
        try:
            name, address, count, kind, *extra = fields
            if not re.fullmatch('[a-z][a-z0-9_]*', name) or name in seen:
                raise ValueError('invalid or duplicate output name')
            if kind not in FORMATS:
                raise ValueError(f'unknown content format {kind}')
            if len(extra) != (1 if kind == 'text' else 0):
                raise ValueError('only text spans require a string count')
            item = Entry(name, int(address, 16), int(count), kind, int(extra[0]) if extra else 0)
            item.check(end, limit)
        except ValueError as exc:
            raise ValueError(f'{path}:{number}: {exc}') from exc
        seen.add(name)
        end = item.address + item.size
        result.append(item)
    if not result:
        raise ValueError(f'{path}: no content entries')
    if release.region == 'us':
        return result
    return regional_entries(result, path.parent/release.region/path.name, release.region, program)


def regional_entries(items, path, region, program):
    """Rebase groups of tables which share the US layout."""
    end, limit = DATA_RANGES[region, program]
    columns = 2 if region == 'eu' else 1
    groups = {}
    for number, line in enumerate(path.read_text().splitlines(), 1):
        fields = line.partition('#')[0].split()
        if not fields:
            continue
        name, *values = fields
        if name in groups or len(values) < columns:
            raise ValueError(f'{path}:{number}: duplicate or incomplete group')
        address = values[1 if program == 'JET_PAL.BIN' else 0]
        groups[name] = address, values[columns:]

    result = []
    if items[0].name not in groups:
        raise ValueError(f'{path}: missing first group')
    for item in items:
        try:
            count, strings = item.count, item.strings
            if item.name in groups:
                address, sizes = groups.pop(item.name)
                delta = None if address == '-' else int(address, 16) - item.address
                if sizes:
                    if item.kind == 'text':
                        count, strings = map(int, sizes)
                    else:
                        count, = map(int, sizes)
            if delta is None:
                continue
            entry = Entry(item.name, item.address + delta, count, item.kind, strings)
            entry.check(end, limit)
        except ValueError as exc:
            raise ValueError(f'{path}: {item.name}: {exc}') from exc
        end = entry.address + entry.size
        result.append(entry)
    if groups:
        raise ValueError(f'{path}: unknown groups: {", ".join(groups)}')
    return result


def literal(value):
    if isinstance(value, float):
        if not isfinite(value):
            raise ValueError('nonfinite float')
        # Nine significant digits round trip through a single-precision
        # compiler literal. Give integral values a decimal point, even -0.
        number = format(value, '.9g')
        if '.' not in number and 'e' not in number:
            number += '.0'
        return number + 'F'
    if isinstance(value, bytes):
        # Preserve Shift JIS and the game's own single-byte glyphs with any
        # host source encoding. Escape every byte so hex digits never run together.
        return '"' + ''.join(f'\\x{c:02x}' for c in value) + '"'
    return str(value) if value <= 0x7fffffff else f'0x{value:08x}U'


def group(values):
    return '{' + ', '.join(values) + '}'


def rows(values, width):
    return group(group(values[i:i + width]) for i in range(0, len(values), width))


def record(kind, fields):
    if kind == 'event':
        number, flags, name, stage, area = fields
        fields = (number, flags, name.rstrip(b'\0'), stage, area)
    elif kind == 'song':
        title, artist = fields
        fields = (title.rstrip(b'\0'), artist.rstrip(b'\0'))
    elif kind == 'stream_file':
        part, entry_id, name = fields
        fields = (part, entry_id, name.rstrip(b'\0'))
    v = list(map(literal, fields))
    if kind == 'light':
        return group([*v[:3], group(v[3:6]), *v[6:]])
    if kind == 'color':
        return rows(v, 3)
    if kind in ('object_light', 'object_direction'):
        return group([group(v[:3]), *v[3:]])
    if kind == 'action_pair':
        return rows(v, 8)
    if kind == 'quad':
        return group([v[0], rows(v[1:13], 3), group(v[13:16]), group(v[16:19]), v[19]])
    if kind == 'plane':
        # Each plane has its own external name, so the source supplies braces.
        return ', '.join([group(v[:3]), group(v[3:6]), rows(v[6:18], 3),
                          group(v[18:21]), group(v[21:24]), group(v[24:])])
    if kind == 'sphere':
        return ', '.join([group(v[:3]), v[3]])
    if kind == 'vector_row3':
        return rows(v, 3)
    if kind == 'region':
        keys = [group([group(v[i:i+3]), v[i+3]]) for i in (46, 50)]
        return group([v[0], group([rows(v[1:37], 3)]), group(v[37:40]),
                      group(v[40:43]), *v[43:46], group(keys)])
    if kind == 'volume':
        return group([rows(v, 3)])
    if kind == 'lcd':
        return rows(v, 6)
    if kind == 'ambient_source':
        return group([v[0], v[1], group(v[2:5]), v[5]])
    if kind in ('transition_pair', 'transition_row5', 'replay_script'):
        return rows(v, 2)
    if kind == 'archive_read_pair':
        pair = [group([v[i], v[i+1], f'READ_POINTER((void *)(unsigned long){v[i+2]})',
                       f'READ_POINTER({v[i+3]})', *v[i+4:i+8]])
                for i in (0, 8)]
        return group(pair)
    if kind == 'graffiti_sequence_row':
        return group(group([group(v[i:i+3]), v[i+3]]) for i in range(0, 28, 4))
    if kind in ('camera', 'camera_obj'):
        parts = [group(v[0:3]), group(v[3:6]), v[6], v[7], v[8], v[9],
                 group(v[10:13]), group(v[13:16])]
        return ', '.join(parts) if kind == 'camera_obj' else group(parts)
    if kind == 'sprite':
        return group([*v[:10], group(v[10:14]), *v[14:18]])
    if kind == 'hit_settings':
        return ', '.join([*v[:6], rows(v[6:12], 2), *v[12:60], group(v[60:63])])
    if kind == 'hit_stats':
        bounds = []
        for i in range(74, 159, 17):
            b = v[i:i + 17]
            bounds.append(group([group(b[0:3]), group(b[3:6]), group(b[6:9]),
                                 group(b[9:12]), group(b[12:15]), b[15], b[16]]))
        return group([*v[:8], group(v[8:18]), *v[18:28], rows(v[28:36], 2),
                      *v[36:40], group(v[40:42]), *v[42:74], group(bounds)])
    return group(v)


def music_record(kind, fields, clips):
    """Turn an original clip address into a linkable reference in the new array."""
    pointer = fields[1] if kind == 'clip' else fields[0]
    reference = '0'
    if pointer:
        if clips is None:
            raise ValueError('missing music clip table')
        index, remainder = divmod(pointer - clips.address, FORMATS['clip'].size)
        if remainder or not 0 <= index < clips.count:
            raise ValueError(f'invalid music clip reference {pointer:08x}')
        reference = f'&clips[{index}]'
    if kind == 'clip':
        return group([literal(fields[0]), group([reference])])
    return group([reference, literal(fields[1]), literal(fields[2])])


def asset_pointer(kind, address):
    if address == 0:
        return '0'
    if kind == 'enemy_motion' and address == 0xffffffff:
        return 'UNUSED_MOTION'
    (buffer, start, end), pointer = ASSET_POINTERS[kind]
    offset = address - BUFFERS[buffer]
    if offset % 4 or not start <= offset < end:
        raise ValueError(f'invalid {kind} pointer {address:08x}')
    return f'({pointer})({buffer} + 0x{offset:x})'


def initializer(item, image, clips=None):
    start = item.address - LOAD_ADDRESS
    if image is None:
        # An empty visibility list still has to terminate at every cell offset.
        data = bytes([255 if item.kind == 'cells' else 0]) * item.size
    else:
        data = image[start:start + item.size]
        if len(data) != item.size:
            raise ValueError(f'{item.name}: short game image')

    if item.kind == 'text':
        if image is None:
            lines = ['""'] * item.strings
        else:
            if not data.endswith(b'\0') or data.count(b'\0') != item.strings:
                raise ValueError(f'{item.name}: unexpected string boundaries')
            lines = map(literal, data[:-1].split(b'\0'))
    else:
        fields = FORMATS[item.kind].iter_unpack(data)
        if item.kind in ('i32', 'cells', 'u16', 'u32', 'u8', 'f32'):
            values = [literal(value) for value, in fields]
            if item.kind == 'cells' and values[-1] != '-1':
                raise ValueError(f'{item.name}: unterminated visibility list')
            width = 8 if item.kind == 'f32' else 12
            lines = (', '.join(values[i:i + width]) for i in range(0, len(values), width))
        elif item.kind in ASSET_POINTERS:
            lines = (asset_pointer(item.kind, address) for address, in fields)
        elif item.kind in ('clip', 'playlist'):
            lines = (music_record(item.kind, row, clips) for row in fields)
        else:
            lines = (record(item.kind, row) for row in fields)
    try:
        return ''.join(f'    {line},\n' for line in lines)
    except ValueError as exc:
        raise ValueError(f'{item.name}: {exc}') from exc


def generate(out: Path, image: bytes | None, *, program=None) -> int:
    """Write changed includes in out/content. Return the span total in bytes, or zero for stubs."""
    program = program or disc.RELEASE.game
    items = entries(program=program)
    if image is not None:
        disc.checked(program, image)
    clips = next((item for item in items if item.kind == 'clip'), None)
    target = out / 'content'
    target.mkdir(parents=True, exist_ok=True)
    stale = {path.name for path in target.glob('*.inc')} - {item.name + '.inc' for item in items}
    if stale:
        raise ValueError(f'{target}: unexpected includes: {", ".join(sorted(stale))}')
    with TemporaryDirectory(dir=target) as folder:
        for item in items:
            path = target / (item.name + '.inc')
            data = initializer(item, image, clips).encode('ascii')
            if path.exists() and path.read_bytes() == data:
                continue
            (Path(folder) / path.name).write_bytes(data)
        for temp in sorted(Path(folder).iterdir()):
            temp.replace(target / temp.name)
    return sum(item.size for item in items) if image is not None else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, help='generated include directory')
    parser.add_argument('--stub', action='store_true', help='emit placeholders without a disc')
    args = parser.parse_args()
    program = disc.RELEASE.game
    root = disc.RELEASE.directory('build')
    if disc.RELEASE.region != 'us':
        root /= Path(program).stem
    out = args.output or root / ('stub' if args.stub else 'gen')
    try:
        image = None if args.stub else (disc.ORIG/program).read_bytes()
        size = generate(out, image, program=program)
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
    print(f'{out}/content: {size:,} bytes from {program}' if image is not None
          else f'{out}/content: placeholder initializers')


if __name__ == '__main__':
    main()
