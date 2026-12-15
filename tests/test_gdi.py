"""GDI listing, extraction and rebuilding on a tiny two-directory volume."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


BLOCK = 2048
TRACKS = '3\n1 0 4 2048 first\n2 1 0 2352 audio\n3 45000 4 2048 "data"'


def paired(value, width=4):
    return value.to_bytes(width, 'little') + value.to_bytes(width, 'big')


def record(name, lba, size=BLOCK, directory=True):
    row = bytearray((34 + len(name)) & ~1)
    row[0] = len(row)
    row[2:18] = paired(lba) + paired(size)
    row[25] = 2 if directory else 0
    row[28:32] = paired(1, 2)
    row[32] = len(name)
    row[33:33+len(name)] = name
    return row


def data_track():
    # Rebuilding edited files requires a recognized boot header.
    sectors = [bytearray(BLOCK) for _ in range(24)]
    sectors[0][:16] = b'SEGA SEGAKATANA '
    sectors[0][0x3e] = ord('0')
    sectors[0][0x60:0x70] = b'BOOT'.ljust(16)
    pvd = sectors[16]
    pvd[:7] = b'\x01CD001\x01'
    pvd[80:88] = paired(len(sectors))
    pvd[120:132] = paired(1, 2) * 2 + paired(BLOCK, 2)
    pvd[132:140] = paired(22)
    pvd[140:144] = (45018).to_bytes(4, 'little')
    pvd[148:152] = (45019).to_bytes(4, 'big')
    pvd[156:190] = record(b'\0', 45020)
    sectors[17][:7] = b'\xffCD001\x01'
    for sector, order in ((18, 'little'), (19, 'big')):
        parent = (1).to_bytes(2, order)
        sectors[sector][:10] = b'\x01\0' + (45020).to_bytes(4, order) + parent + b'\0\0'
        sectors[sector][10:22] = b'\x03\0' + (45021).to_bytes(4, order) + parent + b'ART\0'
    root = record(b'ART', 45021) + record(b'BOOT', 45023, 4, False)
    for i, child in ((20, root), (21, record(b'AB', 45022, 4, False))):
        sectors[i][:68] = record(b'\0', 45000 + i) + record(b'\1', 45020)
        sectors[i][68:68+len(child)] = child
    sectors[22][:4] = b'beat'
    sectors[23][:4] = b'boot'
    return bytearray().join(sectors)


@unittest.skipUnless(shutil.which('cc'), 'host C compiler unavailable')
class GdiTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        build = tempfile.TemporaryDirectory()
        cls.addClassCleanup(build.cleanup)
        cls.tool = Path(build.name)/'gdi'
        subprocess.run(['cc', '-std=c99', 'tools/gdi/main.c', 'tools/gdi/gdi.c', '-o', cls.tool],
                       check=True)

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.image = self.root/'test.gdi'
        self.image.write_text(TRACKS)
        (self.root/'first').write_bytes(bytes(BLOCK))
        (self.root/'audio').write_bytes(bytes(2352))
        self.data = self.root/'data'
        self.data.write_bytes(data_track())

    def gdi(self, command, *args, status=0):
        result = subprocess.run([self.tool, command, self.image, *args], cwd=self.root,
                                capture_output=True, text=True)
        self.assertEqual(result.returncode, status, result.stderr)
        return result

    def test_extract_and_rebuild(self):
        self.gdi('extract', 'out/tree/', '//ART//AB')
        out = self.root/'out/tree/ART/AB'
        self.assertEqual(out.read_bytes(), b'beat')
        out.write_bytes(b'edit')
        self.gdi('extract', 'out/tree', status=2)
        self.assertEqual(out.read_bytes(), b'edit')
        self.gdi('rebuild', 'new', '--replace', 'ART/AB', out)
        self.image = self.root/'new/test.gdi'
        self.gdi('extract', self.root/'copy')
        self.assertEqual((self.root/'copy/ART/AB').read_bytes(), b'edit')

    def test_rebuild_preserves_audio_offset_and_sectors(self):
        audio = b'prefix' + b'a' * 2352 + b'b' * 2352
        self.image.write_text(TRACKS.replace('2352 audio', '2352 audio 6'))
        (self.root/'audio').write_bytes(audio)
        self.gdi('rebuild', 'new')
        self.assertEqual((self.root/'new/audio').read_bytes(), audio)

    def test_directory_symlink(self):
        outside = self.root/'outside'
        outside.mkdir()
        (self.root/'out').mkdir()
        (self.root/'out/ART').symlink_to(outside, target_is_directory=True)
        for path in ('', 'ART', 'ART/AB'):
            result = self.gdi('extract', 'out', path, status=2)
            self.assertIn("out/ART: can't write", result.stderr)
            self.assertEqual(list(outside.iterdir()), [])

    def test_quoted_offset(self):
        for suffix in ('', ' 0', '\t0'):
            self.image.write_text(TRACKS + suffix)
            self.assertIn('ART/AB', self.gdi('list').stdout)
        self.image.write_text(TRACKS + '0')
        self.gdi('list', status=1)

    def test_overlapping_data_tracks(self):
        self.image.write_text(TRACKS.replace('1 0 4', '1 45000 4'))
        self.gdi('list', status=1)

    def test_missing_name_padding(self):
        self.gdi('list')
        track = data_track()
        track[21*BLOCK + 68] = 35
        self.data.write_bytes(track)
        for command in ('list', 'map'):
            self.gdi(command, status=1)

    def test_path_table_exceeds_volume(self):
        self.gdi('map')
        track = data_track()
        track[16*BLOCK + 132:16*BLOCK + 140] = paired(1 << 30)
        self.data.write_bytes(track)
        self.gdi('map', status=1)
