"""Prepare regional build inputs or publish a GCC Dreamcast disc."""
import argparse
from dataclasses import dataclass
import fcntl
from hashlib import sha256
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

import assets
from assets import check_input
import disc
from regions import BOOT as PROGRAM, RELEASE


def port_dir(release, scenery):
    if scenery == '1':
        return release.port_dir
    if scenery == '0':
        return release.port_dir/'baseline'
    raise SystemExit('set SHINE_SCENERY to 0 or 1')


SHINE_SCENERY = os.environ.get('SHINE_SCENERY', '1')
OUT = port_dir(RELEASE, SHINE_SCENERY)


@dataclass(frozen=True)
class Layout:
    free: int  # gap after the ISO directory records
    movable: int  # first file before the boot program that can move into the gap
    boot: int


LAYOUTS = {
    'us': Layout(45039, 546043, 547498),
    'jp': Layout(45037, 545398, 547511),
    'eu': Layout(45046, 545822, 548833),
}
BOOT_END = 549000


def prepare_assets(gdi):
    inventory = assets.extract(gdi)
    count = sum(len(asset.members) for asset in inventory.values())
    print(f'{assets.OUTPUT}: {len(inventory)} game files, {count} AFS members')


def extract(gdi):
    OUT.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=OUT.parent) as temp:
        root = Path(temp)
        # Identify the release by its boot file before asking for EU-only files.
        programs = {}
        for name in RELEASE.programs:
            subprocess.run(['build/gdi', 'extract', gdi, root, name], check=True)
            programs[name] = disc.checked(name, (root/name).read_bytes())
    prepare_assets(gdi)
    disc.install(programs)


def extents(gdi):
    """Return (start LBA, sector count) per file and space after the directories."""
    files = {}
    available = 0
    listing = subprocess.check_output(['build/gdi', 'map', gdi], text=True)
    for line in listing.splitlines():
        fields = line.split()
        if len(fields) < 3:
            continue
        if fields[0] == str(LAYOUTS[RELEASE.region].free) and fields[2:] == ['unreferenced']:
            available = int(fields[1])
        if len(fields) >= 4 and fields[2].isdigit():
            if fields[3] == PROGRAM and fields[4:] != ['(boot)']:
                raise ValueError(f'{gdi}: unrecognized boot file')
            files[fields[3]] = (int(fields[0]), int(fields[1]))
    return files, available


def sectors(size):
    return (size + 2047) // 2048


def layout(gdi, size):
    # The boot file keeps its exclusive end sector even when it shrinks.
    retail = LAYOUTS[RELEASE.region]
    start = BOOT_END - sectors(size)
    if size <= 0 or start < retail.movable:
        raise ValueError('invalid boot size')
    files, available = extents(gdi)
    if files.get(PROGRAM) != (retail.boot, BOOT_END - retail.boot):
        raise ValueError('unexpected boot extent')
    if start >= retail.boot:
        return start, {}

    # The standalone EU game replaces the small video mode selector. Keep
    # both retail games intact in the free space after the directories.
    # US and JP use the same gap for Passport and the loading screens.
    if RELEASE.region == 'eu':
        movable = RELEASE.programs[1:]
    else:
        movable = ('2_DP.BIN', 'DP2.INI', 'MAIGO.BIN', 'SG_DPLDR.BIN', *RELEASE.root_files[1:])
    moved = {}
    source, dest = retail.movable, retail.free
    for name in movable:
        lba, length = files.get(name, (0, 0))
        if lba != source or length <= 0 or length > available:
            raise ValueError(f'unexpected disc layout at {name}')
        moved[name] = dest
        dest += length
        source += length
        available -= length
    if source != retail.boot:
        raise ValueError('unexpected end of relocation span')
    return start, moved


def publish(staging, dest):
    with dest.with_suffix('.lock').open('a') as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        _publish(staging, dest)


def _publish(staging, dest):
    # Keep the backup outside temporary storage so even a failed rollback
    # leaves the previous image available for recovery.
    backup = dest.with_suffix('.previous')
    if backup.exists() or backup.is_symlink():
        raise ValueError(f'previous disc still at {backup}')
    marker = dest/'.generated'
    replace = dest.exists() or dest.is_symlink()
    if replace and (dest.is_symlink() or marker.is_symlink() or not marker.is_file()):
        raise ValueError(f'refusing to overwrite {dest}')
    try:
        if replace:
            dest.rename(backup)
        staging.rename(dest)
    except BaseException:
        if backup.exists() and not dest.exists():
            backup.rename(dest)
        raise
    if backup.exists():
        shutil.rmtree(backup)


def rebuild(gdi):
    program = (OUT/PROGRAM).read_bytes()
    report = json.loads((OUT/'manifest.json').read_text())
    if (not isinstance(report, dict) or report.get('base') != disc.DIGESTS[RELEASE.game] or
            report.get('sha256') != sha256(program).hexdigest() or
            ('shine_scenery' in report and report['shine_scenery'] != int(SHINE_SCENERY))):
        raise ValueError('GCC program differs from its build manifest')
    dest = OUT/'disc'
    check_input(gdi, dest)
    start, moved = layout(gdi, len(program))
    placement = ['--place', PROGRAM, str(start)]
    for name, lba in moved.items():
        placement.extend(['--place', name, str(lba)])

    extra_replace = []
    asset_overrides = {}
    stagechk_path = OUT/'STAGECHK.AFS'
    stagechk_lba = None
    if SHINE_SCENERY == '1':
        if not stagechk_path.is_file() or assets.file_hash(stagechk_path) != report.get('shine_worlds'):
            raise ValueError('STAGECHK.AFS differs from the linked Shine directory')
        files_in, free_sectors = extents(gdi)
        retail = LAYOUTS[RELEASE.region]
        gap_cursor = retail.free
        for name, lba in moved.items():
            gap_cursor = max(gap_cursor, lba + files_in[name][1])
        used_in_gap = gap_cursor - retail.free
        need = sectors(stagechk_path.stat().st_size)
        if used_in_gap + need > free_sectors:
            raise ValueError('not enough free gap sectors for STAGECHK.AFS')
        stagechk_lba = gap_cursor
        extra_replace = ['--replace', 'JETRADIO/STAGECHK.AFS', stagechk_path,
                         '--place', 'JETRADIO/STAGECHK.AFS', str(stagechk_lba)]
        asset_overrides['JETRADIO/STAGECHK.AFS'] = report['shine_worlds']

    with tempfile.TemporaryDirectory(dir=OUT) as temp:
        root = Path(temp)
        before, after, staging = root/'before', root/'after', root/'new'
        originals = sorted(disc.DIGESTS.keys() | moved.keys())
        subprocess.run(['build/gdi', 'extract', gdi, before, *originals], check=True)
        for name in disc.DIGESTS:
            disc.checked(name, (before/name).read_bytes())
        prepare_assets(gdi)
        if SHINE_SCENERY == '1' and 'shine_models' in report:
            import shine_models
            for name, path, digest in shine_models.stage(root/'models', stagechk_path, report['shine_models']):
                if name == 'JETRADIO/STAGECHK.AFS':
                    extra_replace[2] = path
                else:
                    extra_replace.extend(['--replace', name, path])
                asset_overrides[name] = digest
        boot = root/PROGRAM
        boot.write_bytes(program)
        subprocess.run(['build/gdi', 'rebuild', gdi, staging, '--replace', PROGRAM,
                        boot, *placement, *extra_replace], check=True)
        new, = staging.glob('*.gdi')
        files, _ = extents(new)
        if files.get(PROGRAM) != (start, sectors(len(program))):
            raise ValueError('boot file at unexpected sectors after GDI rebuild')
        if stagechk_lba is not None:
            if files.get('JETRADIO/STAGECHK.AFS') != (stagechk_lba, need):
                raise ValueError('STAGECHK.AFS at unexpected sectors after GDI rebuild')
        for name in asset_overrides:
            if name != 'JETRADIO/STAGECHK.AFS' and files.get(name) != files_in.get(name):
                raise ValueError(f'{name} moved during model compilation')
        subprocess.run(['build/gdi', 'extract', new, after, *originals], check=True)
        if (after/PROGRAM).read_bytes() != program:
            raise ValueError('boot file differs after GDI rebuild')
        for name in originals:
            if name == PROGRAM:
                continue
            data = (before/name).read_bytes()
            if (after/name).read_bytes() != data:
                raise ValueError(f'{name} changed during GDI rebuild')
            if name in moved and files.get(name) != (moved[name], sectors(len(data))):
                raise ValueError(f'{name} at unexpected sectors after GDI rebuild')
        assets.check(new, overrides=asset_overrides or None)
        (staging/'.generated').touch()
        publish(staging, dest)
        print('Built', dest/new.name)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    action = parser.add_mutually_exclusive_group(required=True)
    action.add_argument('--extract', type=Path, metavar='GDI', help='extract original programs and game assets')
    action.add_argument('--disc', type=Path, metavar='GDI', help='build a disc with the GCC executable')
    args = parser.parse_args()
    try:
        if args.extract:
            extract(args.extract)
        else:
            rebuild(args.disc)
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        parser.exit(1, f'dc: {exc}\n')
