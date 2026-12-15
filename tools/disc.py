"""Verify and install the selected Dreamcast release's original programs."""
from hashlib import sha256
import os
from pathlib import Path
import re
import sys
import tempfile
from zipfile import BadZipFile, ZipFile

from regions import BOOT, RELEASE, RELEASES


def checksums(path, release=RELEASE):
    expected = set(release.programs)
    result = {}
    for line in path.read_text().splitlines():
        digest, name = line.split()
        if name not in expected or not re.fullmatch('[0-9a-f]{64}', digest):
            raise ValueError(f'invalid program checksum for {name}')
        expected.remove(name)
        result[name] = digest
    if expected:
        raise ValueError(f'missing program checksums for {sorted(expected)}')
    return result


DIGESTS = checksums(RELEASE.sums)
ORIG = RELEASE.directory('orig')


def checked(name, data):
    digest = sha256(data).hexdigest()
    if digest != DIGESTS[name]:
        for other in RELEASES.values():
            if other != RELEASE and checksums(other.sums, other).get(name) == digest:
                raise ValueError(f'{name} matches {other.label}. Use REGION={other.region}.')
        raise ValueError(f'{name} differs from {RELEASE.label}')
    return data


def read_programs(archive):
    with ZipFile(archive) as disc, disc.open('track03.bin') as track:
        # All three releases use raw Mode 1 sectors at LBA 45000.
        # Read programs in LBA order to avoid reinflating the track between files.
        def read(lba, length):
            if lba < 45000 or length <= 0 or length > 4 * 1024 * 1024:
                raise ValueError('invalid extent')
            track.seek((lba - 45000) * 2352)
            n = (length + 2047) // 2048
            block = track.read(n * 2352)
            if len(block) != n * 2352:
                raise ValueError('short track')
            return b''.join(block[i + 16:i + 2064] for i in range(0, len(block), 2352))[:length]

        def extent(record):
            return int.from_bytes(record[2:6], 'little'), int.from_bytes(record[10:14], 'little')

        boot = read(45000, 256)
        if boot[64:80] != RELEASE.signature or boot[96:108] != BOOT.encode('ascii'):
            for other in RELEASES.values():
                if other != RELEASE and boot[64:80] == other.signature:
                    raise ValueError(f'Found {other.label}. Use REGION={other.region}.')
            raise ValueError(f'expected {RELEASE.label} with {BOOT}')
        pvd = read(45016, 2048)
        if pvd[:7] != b'\x01CD001\x01':
            raise ValueError('invalid primary volume descriptor')
        entries = read(*extent(pvd[156:]))
        i = 0
        programs = []
        while i < len(entries):
            if not entries[i]:
                i += 2048 - i % 2048
                continue
            row = entries[i:i + entries[i]]
            if (len(row) < 34 or len(row) != row[0] or row[32] == 0 or
                    33 + row[32] > len(row) or i % 2048 + len(row) > 2048):
                raise ValueError('invalid ISO directory record')
            name = row[33:33 + row[32]].split(b';')[0].decode('ascii')
            if name in DIGESTS:
                programs.append((*extent(row), name))
            i += len(row)
        if sorted(n for _, _, n in programs) != sorted(DIGESTS):
            raise ValueError('unexpected disc directory')
        return {n: checked(n, read(lba, size)) for lba, size, n in sorted(programs)}


def setup(archive):
    if archive:
        # An explicitly supplied disc must agree even if the cache is complete.
        install(read_programs(archive))
    else:
        for name in DIGESTS:
            if not (ORIG/name).is_file():
                raise ValueError(f'Missing {ORIG/name}. Run make setup REGION={RELEASE.region} '
                                 'DISC="/path/to/disc.zip"')
            checked(name, (ORIG/name).read_bytes())
        print(f'{RELEASE.label} programs verified in {ORIG}/')


def install(programs):
    if programs.keys() != DIGESTS.keys():
        raise ValueError(f'expected {", ".join(DIGESTS)}')
    out = ORIG
    out.mkdir(parents=True, exist_ok=True)
    for name, data in programs.items():
        checked(name, data)
        if (out/name).exists():
            checked(name, (out/name).read_bytes())
    for name, data in programs.items():
        if not (out/name).exists():
            # Publish each complete file once, even with concurrent setup jobs.
            with tempfile.TemporaryDirectory(dir=out) as staging:
                copy = Path(staging)/name
                copy.write_bytes(data)
                try:
                    os.link(copy, out/name)
                except FileExistsError:
                    pass
        checked(name, (out/name).read_bytes())
        print(f'{out/name!s:28} {len(data):9,} bytes')


if __name__ == '__main__':
    try:
        setup(sys.argv[1] if len(sys.argv) > 1 else None)
    except (OSError, ValueError, BadZipFile, KeyError) as exc:
        sys.exit(f'disc: {exc}')
