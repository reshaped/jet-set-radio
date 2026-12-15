"""Retail releases and their independent input and output directories."""
from dataclasses import dataclass
import os
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
BOOT = '1ST_READ.BIN'
PAL = os.environ.get('PAL', '60')
TEXTURES = ('0GDTEX.PVR', 'YOMIKOMICHU.PVR')
LOCALIZED = TEXTURES + tuple(f'YOMIKOMICHU_{lang}.PVR' for lang in 'EFGS')


@dataclass(frozen=True)
class Release:
    region: str
    product: str
    version: str
    game_files: int
    root_files: tuple[str, ...]
    programs: tuple[str, ...] = (BOOT,)
    directories: tuple[str, ...] = ('JETRADIO',)

    @property
    def label(self):
        return f'{self.product} {self.region.upper()} {self.version}'

    @property
    def signature(self):
        return f'{self.product:10}{self.version}'.encode('ascii')

    @property
    def sums(self):
        return ROOT/'SHA256SUMS' if self.region == 'us' else ROOT/'config'/self.region/'SHA256SUMS'

    @property
    def assets(self):
        return ROOT/'config'/f'{self.region}-disc.sha256'

    @property
    def game(self):
        if self.region == 'eu':
            return 'JET_PAL.BIN' if PAL == '50' else 'JET.BIN'
        return BOOT

    @property
    def port_dir(self):
        root = self.directory('build/dc')
        return root/PAL if self.region == 'eu' else root

    def directory(self, parent):
        # Keep the original US checkout and build paths.
        return Path(parent) if self.region == 'us' else Path(parent)/self.region


RELEASES = {
    'us': Release('us', 'MK-51058', 'V1.005', 328, TEXTURES),
    'eu': Release('eu', 'MK-5105850', 'V1.002', 351, LOCALIZED + ('GINSU.INI', 'GINXFER.BIN'),
                  (BOOT, 'JET.BIN', 'JET_PAL.BIN'), ('JETRADIO', 'JETMENU')),
    'jp': Release('jp', 'HDR-0128', 'V1.001', 353, LOCALIZED),
}

try:
    RELEASE = RELEASES[os.environ.get('REGION', 'us')]
except KeyError as exc:
    raise SystemExit(f'Unknown REGION={exc.args[0]!r}. Choose us, eu or jp.') from None

if RELEASE.region == 'eu' and PAL not in ('50', '60'):
    raise SystemExit(f'Unknown PAL={PAL!r}. Choose 50 or 60.')
