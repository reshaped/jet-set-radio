"""Refresh the game's Shine subset or verify the checked-in snapshot offline."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess

DEST = Path(__file__).resolve().parents[1] / 'external/shine'
MANIFEST = DEST / 'snapshot.json'


def files(root):
    return sorted(p.relative_to(root) for p in (root / 'include').rglob('*.h')) + [
        Path(path) for path in ('LICENSE', 'THIRD_PARTY_NOTICES',
                                'src/core/world.c', 'src/pvr/draw.h',
                                'src/pvr/hw_dc.c', 'src/pvr/world.c',
                                'src/pvr/world_cull.h', 'src/pvr/world_stream.h',
                                'tools/shnw.py', 'tools/contour.py')]


def hashes(root):
    return {str(path): hashlib.sha256((root / path).read_bytes()).hexdigest()
            for path in files(root)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true')
    parser.add_argument('source', type=Path, nargs='?')
    args = parser.parse_args()
    if args.check:
        snapshot = json.loads(MANIFEST.read_text())
        if hashes(DEST) != snapshot['files']:
            raise SystemExit('Shine differs from its snapshot. Run tools/vendor_shine.py.')
        if args.source:
            for name, digest in snapshot['files'].items():
                blob = subprocess.check_output(['git', '-C', args.source, 'show',
                                                f"{snapshot['base']}:{name}"])
                if hashlib.sha256(blob).hexdigest() != digest:
                    raise SystemExit(f'{name} differs from the pinned Shine commit.')
        return
    root = args.source or Path('../shine')
    revision = subprocess.check_output(['git', '-C', root, 'rev-parse', 'HEAD'], text=True).strip()
    digests = hashes(root)
    if subprocess.check_output(['git', '-C', root, 'status', '--porcelain', '--', *digests]):
        raise SystemExit('Commit the Shine source changes before refreshing the snapshot.')
    for name in digests:
        target = DEST / name
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes((root / name).read_bytes())
    for obsolete in set(files(DEST)) - set(files(root)):
        (DEST / obsolete).unlink()
    snapshot = {'upstream': 'https://github.com/reshaped/shine', 'base': revision,
                'files': digests}
    MANIFEST.write_text(json.dumps(snapshot, indent=2, sort_keys=True) + '\n')


if __name__ == '__main__':
    main()
