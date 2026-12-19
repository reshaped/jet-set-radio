"""Extract and index the game files on a Jet Set Radio series disc."""
from __future__ import annotations

import argparse
from dataclasses import asdict, dataclass
from hashlib import sha256
import json
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile

from regions import RELEASE


MANIFEST = RELEASE.assets
OUTPUT = RELEASE.directory('build/dc')/'assets'
MENU = {'JETMENU/' + name for name in (
    'MANATEE.DRV', 'NEWMAP.MLT', 'SYS_SE.MPB', 'SYS_SE.MSB',
    'PAL_TEST.PVR', 'PAL_TVTEST2.PVR', 'TV_SETTING.PVR', 'TV_TEST.PVR',
)}


@dataclass(frozen=True)
class Member:
    ordinal: int
    name: str | None
    offset: int
    size: int


@dataclass(frozen=True)
class Asset:
    size: int
    sha256: str
    members: tuple[Member, ...] = ()


def checksums(path: Path, release=RELEASE) -> dict[str, str]:
    required = set(release.root_files)
    if 'JETMENU' in release.directories:
        required.update(MENU)
    hashes = {}
    for line in path.read_text().splitlines():
        digest, name = line.split()
        if name not in required and not re.fullmatch(r'JETRADIO/[A-Z0-9_]+\.(AFS|ADX|MLT|DRV)', name):
            raise ValueError(f'unexpected game asset {name}')
        if name in hashes or not re.fullmatch('[0-9a-f]{64}', digest):
            raise ValueError(f'invalid asset checksum for {name}')
        hashes[name] = digest
    if len(hashes) != release.game_files + len(required) or not required.issubset(hashes):
        raise ValueError(f'incomplete asset inventory for {release.label}')
    return hashes


def file_hash(path: Path) -> str:
    digest = sha256()
    with path.open('rb') as stream:
        while data := stream.read(1024 * 1024):
            digest.update(data)
    return digest.hexdigest()


def members(path: Path) -> tuple[Member, ...]:
    """Read the sector-aligned AFS directory in game lookup order."""
    size = path.stat().st_size
    with path.open('rb') as stream:
        def read(offset, length):
            if offset < 0 or offset + length > size:
                raise ValueError(f'{path}: AFS table outside archive')
            stream.seek(offset)
            data = stream.read(length)
            if len(data) != length:
                raise ValueError(f'{path}: short AFS table')
            return data

        magic, count, first = struct.unpack('<4sII', read(0, 12))
        if magic != b'AFS\0' or not count or first < 8 * count + 16:
            raise ValueError(f'{path}: invalid AFS header')
        entries = read(8, 8 * count)
        # The last eight bytes before the first payload locate the name
        # table. FONT3DTEX, PROMO and TESTPLAY omit it entirely.
        start, length = struct.unpack('<II', read(first - 8, 8))
        if (start or length) and (start < first or length != count * 48):
            raise ValueError(f'{path}: invalid AFS name table')
        names = read(start, length)

    result = []
    end = first
    for i, (offset, length) in enumerate(struct.iter_unpack('<II', entries)):
        if offset % 2048 or offset < end or offset + length > (start or size):
            raise ValueError(f'{path}: invalid extent for AFS member {i}')
        end = offset + length
        name = None
        if names:
            raw, stored = struct.unpack_from('<32s12xI', names, i * 48)
            if stored != length:
                raise ValueError(f'{path}: conflicting sizes for AFS member {i}')
            name = raw.partition(b'\0')[0].decode('ascii')
        result.append(Member(i, name, offset, length))
    return tuple(result)


def describe(path: Path, digest: str) -> Asset:
    entries = members(path) if path.suffix == '.AFS' else ()
    return Asset(path.stat().st_size, digest, entries)


def partition_table(archive: Path) -> str:
    """ADXF stores the first sector followed by one sector count per member."""
    entries = members(archive)
    start = entries[0].offset
    sectors = [start // 2048]
    for member in entries:
        if member.offset != start:
            raise ValueError(f'{archive}: gap before member {member.ordinal}')
        sectors.append((member.size + 2047) // 2048)
        start += sectors[-1] * 2048
    if max(sectors) > 0xffff:
        raise ValueError(f'{archive}: member exceeds ADXF sector range')
    data = ', '.join(map(str, sectors))
    return (f'{{"{archive.name}", {archive.stat().st_size}, {len(entries)}, '
            f'(const Uint16[]){{{data}}}}},\n')


def write_partitions(include: Path, root: Path | None, *, worlds: Path | None = None) -> None:
    """Disc builds can skip the separate header read for each archive at boot."""
    tables = []
    if root is not None:
        for name, digest in sorted(checksums(MANIFEST).items()):
            if not name.endswith('.AFS'):
                continue
            path = root/name
            if file_hash(path) != digest:
                raise ValueError(f'{path} differs from {RELEASE.label}')
            # Verify the original above, index the final sector-aligned file.
            if name == 'JETRADIO/STAGECHK.AFS' and worlds is not None:
                path = worlds
            tables.append(partition_table(path))
    include.mkdir(parents=True, exist_ok=True)
    path = include/'partitions.inc'
    data = ''.join(tables)
    if not path.exists() or path.read_text() != data:
        with tempfile.TemporaryDirectory(dir=include) as tmp:
            output = Path(tmp)/path.name
            output.write_text(data)
            output.replace(path)


def inventory(root: Path, hashes: dict[str, str]) -> dict[str, Asset]:
    result = {}
    for name, digest in hashes.items():
        path = root/name
        if not path.is_file() or file_hash(path) != digest:
            raise ValueError(f'{path} differs from {RELEASE.label}')
        result[name] = describe(path, digest)
    return result


def check_disc_file_list(gdi: Path, hashes: dict[str, str]) -> None:
    if gdi.is_dir():
        expected = [name for name in hashes if '/' in name]
        names = [path.relative_to(gdi).as_posix() for directory in RELEASE.directories
                 for path in (gdi/directory).iterdir()]
    else:
        expected = list(hashes)
        rows = subprocess.check_output(['build/gdi', 'list', gdi, *RELEASE.directories,
                                        *RELEASE.root_files], text=True)
        names = [row.split(None, 1)[1] for row in rows.splitlines()]
    if sorted(names) != sorted(expected):
        raise ValueError(f'{gdi}: unexpected game directory for {RELEASE.label}')


def check(gdi: Path, overrides: dict[str, str] | None = None) -> dict[str, Asset]:
    """Read back a newly built disc, or check an extracted directory directly."""
    hashes = checksums(MANIFEST)
    if overrides:
        hashes.update(overrides)
    check_disc_file_list(gdi, hashes)
    if gdi.is_dir():
        return inventory(gdi, hashes)
    with tempfile.TemporaryDirectory(dir='build') as tmp:
        subprocess.run(['build/gdi', 'extract', gdi, tmp, *RELEASE.directories,
                        *RELEASE.root_files], check=True)
        return inventory(Path(tmp), hashes)


def check_input(gdi: Path, dest: Path, hashes: dict[str, str] | None = None) -> list[Path]:
    """Keep all disc inputs outside dest and return data tracks for hashing."""
    root = dest.resolve()
    exists = root.exists()

    def outside(path):
        # A symlink under dest can lead back outside it. Publishing the
        # output would remove that link and break the original descriptor.
        pending = list(reversed(path.absolute().parts))
        current = Path()
        links = 0
        while pending:
            part = pending.pop()
            current = current.parent if part == '..' else current/part
            if current == root or (exists and current.is_dir() and current.samefile(root)):
                raise ValueError(f'keep the original disc outside {dest}')
            if current.is_symlink():
                links += 1
                if links > 40:
                    raise ValueError(f'{path}: too many symbolic links')
                pending.extend(reversed(current.readlink().parts))
                current = current.parent

    outside(gdi)
    if gdi.is_dir():
        for directory in RELEASE.directories:
            if root.is_relative_to((gdi/directory).resolve()):
                raise ValueError(f'keep {dest} outside the original {directory} directory')
        if hashes is None:
            hashes = checksums(MANIFEST)
        for name in hashes:
            outside(gdi/name)
        return []
    data = []
    for line in gdi.read_text().splitlines()[1:]:
        if not line.strip():
            continue
        track = re.fullmatch(r'\s*\d+\s+\d+\s+([04])\s+\d+\s+(?:"([^"]+)"|(\S+))(?:\s+\d+)?\s*', line)
        if not track:
            raise ValueError(f'{gdi}: invalid GDI track')
        path = gdi.parent/(track[2] or track[3])
        outside(path)
        if track[1] == '4':
            data.append(path)
    return data


def extract(gdi: Path, dest: Path = OUTPUT) -> dict[str, Asset]:
    """Keep complete files between builds. Repair a missing or stale cache entry."""
    hashes = checksums(MANIFEST)
    if dest.is_symlink() or any((dest/d).is_symlink() for d in RELEASE.directories):
        raise ValueError(f'{dest}: expected a local asset directory')
    tracks = check_input(gdi, dest, hashes)
    check_disc_file_list(gdi, hashes)
    for directory in RELEASE.directories:
        cache = dest/directory
        cache.mkdir(parents=True, exist_ok=True)
        for path in cache.iterdir():
            if path.relative_to(dest).as_posix() not in hashes:
                raise ValueError(f'{path}: unexpected cached game asset')
    receipt = dest/'.source'
    directory = gdi.is_dir()
    key = ''
    if not directory:
        digests = (file_hash(path) for path in (MANIFEST, gdi, *tracks))
        key = sha256(''.join(digests).encode()).hexdigest()
    same = key and receipt.is_file() and not receipt.is_symlink() and receipt.read_bytes() == key.encode()
    missing = {}
    index = {}
    for name, digest in hashes.items():
        path = dest/name
        if path.is_symlink() or not path.is_file() or file_hash(path) != digest:
            missing[name] = digest
        elif same:
            index[name] = describe(path, digest)

    with tempfile.TemporaryDirectory(dir=dest) as tmp:
        stage = Path(tmp)
        if directory:
            index = inventory(gdi, hashes)
            for name in missing:
                (stage/name).parent.mkdir(exist_ok=True)
                shutil.copyfile(gdi/name, stage/name)
                if file_hash(stage/name) != hashes[name]:
                    raise ValueError(f'{gdi/name} changed while copying')
        else:
            # Even a full cache cannot establish that a different input
            # contains the right files. Read those files before reusing it.
            fetch = list(missing) if same else [*RELEASE.directories, *RELEASE.root_files]
            if fetch:
                subprocess.run(['build/gdi', 'extract', gdi, stage, *fetch], check=True)
                index.update(inventory(stage, missing if same else hashes))
        for name in missing:
            (stage/name).replace(dest/name)
        data = json.dumps({name: asdict(index[name]) for name in sorted(index)}, indent=2) + '\n'
        for name, payload in [('index.json', data.encode()), ('.source', key.encode())]:
            path = dest/name
            if path.is_symlink() or not path.is_file() or path.read_bytes() != payload:
                (stage/name).write_bytes(payload)
                (stage/name).replace(path)
    return index


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path, help='GDI or directory of extracted files')
    parser.add_argument('--check', action='store_true', help='read the assets without installing them')
    args = parser.parse_args()
    try:
        assets = check(args.source) if args.check else extract(args.source)
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        parser.exit(1, f'assets: {exc}\n')
    print(f'{len(assets)} game files, {sum(len(a.members) for a in assets.values())} AFS members')
