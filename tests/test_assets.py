"""Regional asset inventories and extraction without a retail disc."""
from hashlib import sha256
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path('tools').absolute()))
import assets
from regions import RELEASES


def archive(named=True):
    # One short file followed by the empty texture slot found in STAGE1.
    data = bytearray(6144 if named else 4096)
    struct.pack_into('<4sIIIII', data, 0, b'AFS\0', 2, 2048, 3, 4096, 0)
    data[2048:2051] = b'abc'
    if named:
        struct.pack_into('<II', data, 2048 - 8, 4096, 96)
        struct.pack_into('<32s12xI', data, 4096, b'map.bin', 3)
        struct.pack_into('<32s12xI', data, 4144, b'empty.bin', 0)
    return data


class Assets(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.out = self.root/'assets'
        self.image = self.root/'fixture.gdi'
        self.image.write_text('3\n1 0 4 2048 data 0\n2 2 0 2352 audio 0\n3 45000 4 2352 "game track" 0\n')
        (self.root/'data').write_bytes(b'low')
        (self.root/'game track').write_bytes(b'high')
        self.stage = 'JETRADIO/STAGE1.AFS'
        self.files = {self.stage: archive(), '0GDTEX.PVR': b'pic', 'YOMIKOMICHU.PVR': b'load'}
        self.hashes = {name: sha256(data).hexdigest() for name, data in self.files.items()}

    def test_manifest(self):
        for region, total, afs, adx in [('us', 330, 95, 231), ('jp', 359, 126, 225), ('eu', 367, 124, 225)]:
            with self.subTest(region=region):
                release = RELEASES[region]
                table = assets.checksums(release.assets, release)
                self.assertEqual(len(table), total)
                self.assertEqual(sum(name.endswith('.AFS') for name in table), afs)
                self.assertEqual(sum(name.endswith('.ADX') for name in table), adx)
                self.assertIn('JETRADIO/MANATEE.DRV', table)
                self.assertIn('JETRADIO/NEWMAP.MLT', table)
        first, *other = assets.MANIFEST.read_text().splitlines()
        for bad in ('', first + '\n' + first, first[1:], '0' * 64 + '  JETRADIO/../FILE.AFS'):
            path = self.root/'hashes'
            path.write_text('\n'.join([bad, *other]))
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                assets.checksums(path)

    def test_members(self):
        path = self.root/'STAGE1.AFS'
        path.write_bytes(archive())
        self.assertEqual(assets.members(path), (
            assets.Member(0, 'map.bin', 2048, 3),
            assets.Member(1, 'empty.bin', 4096, 0)))
        path.write_bytes(archive(named=False))
        self.assertEqual([entry.name for entry in assets.members(path)], [None, None])

    def test_malformed_archive(self):
        path = self.root/'STAGE1.AFS'
        for location, value in ((0, 0), (4, 0xffffffff), (8, 8), (16, 2048),
                                (20, 1), (2040, 8192), (2044, 48), (4140, 1)):
            data = archive()
            struct.pack_into('<I', data, location, value)
            path.write_bytes(data)
            with self.subTest(location=location), self.assertRaises(ValueError):
                assets.members(path)

    def test_partition_index(self):
        self.install(self.out, ['JETRADIO'])
        dest = self.root/'include'
        path = dest/'partitions.inc'
        with patch.object(assets, 'checksums', return_value=self.hashes):
            assets.write_partitions(dest, self.out)
            self.assertEqual(path.read_text(),
                             '{"STAGE1.AFS", 6144, 2, (const Uint16[]){1, 1, 0}},\n')
            (self.out/self.stage).write_bytes(archive(named=False))
            with self.assertRaisesRegex(ValueError, 'differs'):
                assets.write_partitions(dest, self.out)
            assets.write_partitions(dest, None)
            self.assertEqual(path.read_bytes(), b'')

    def test_partition_gap(self):
        data = archive(named=False) + bytes(2048)
        struct.pack_into('<I', data, 16, 6144)
        path = self.root/'STAGE1.AFS'
        path.write_bytes(data)
        with self.assertRaisesRegex(ValueError, 'gap'):
            assets.partition_table(path)

    def install(self, directory, names):
        for name in self.files:
            if name in names or ('JETRADIO' in names and name.startswith('JETRADIO/')):
                path = directory/name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(self.files[name])

    def test_extracted_input(self):
        orig = self.root/'orig'
        self.install(orig, self.files)
        (orig/'1ST_READ.BIN').write_bytes(b'executable')
        with patch.object(assets, 'checksums', return_value=self.hashes):
            self.assertEqual(assets.extract(orig, self.out), assets.check(orig))
            self.assertFalse((self.out/'1ST_READ.BIN').exists())
            (orig/self.stage).write_bytes(b'changed')
            with self.assertRaisesRegex(ValueError, 'STAGE1.AFS'):
                assets.extract(orig, self.out)
            self.assertEqual((self.out/self.stage).read_bytes(), archive())

    def test_extracted_input_with_extra_game_file(self):
        orig = self.root/'orig'
        self.install(orig, self.files)
        (orig/'JETRADIO/EXTRA.ADX').write_bytes(b'extra')
        with patch.object(assets, 'checksums', return_value=self.hashes):
            with self.assertRaisesRegex(ValueError, 'directory'):
                assets.check(orig)
            with self.assertRaisesRegex(ValueError, 'directory'):
                assets.extract(orig, self.out)

    def test_eu_menu_is_extracted_and_verified(self):
        orig = self.root/'orig'
        name = 'JETMENU/PAL_TEST.PVR'
        self.files[name] = b'test chart'
        self.hashes[name] = sha256(self.files[name]).hexdigest()
        self.install(orig, self.files)
        with (patch.object(assets, 'RELEASE', RELEASES['eu']),
              patch.object(assets, 'checksums', return_value=self.hashes)):
            assets.extract(orig, self.out)
            self.assertEqual((self.out/name).read_bytes(), self.files[name])
            (orig/name).write_bytes(b'changed')
            with self.assertRaisesRegex(ValueError, 'PAL_TEST'):
                assets.extract(orig, self.out)
            with self.assertRaisesRegex(ValueError, 'JETMENU'):
                assets.extract(orig, orig/'JETMENU/cache')

    def test_input_texture_points_at_output_index(self):
        orig = self.root/'orig'
        self.install(orig, self.files)
        self.out.mkdir()
        texture = orig/'0GDTEX.PVR'
        index = self.out/'index.json'
        texture.rename(index)
        with patch.object(assets, 'checksums', return_value=self.hashes):
            for target in (index, '/' + str(index)):
                texture.symlink_to(target)
                with self.subTest(target=target), self.assertRaisesRegex(ValueError, 'original disc'):
                    assets.extract(orig, self.out)
                self.assertEqual(index.read_bytes(), self.files[texture.name])
                assets.check(orig)
                texture.unlink()

    def test_output_inside_game_directory(self):
        orig = self.root/'orig'
        self.install(orig, self.files)
        dest = orig/'JETRADIO/cache'
        with patch.object(assets, 'checksums', return_value=self.hashes):
            with self.assertRaisesRegex(ValueError, 'JETRADIO'):
                assets.extract(orig, dest)
            self.assertFalse(dest.exists())
            assets.check(orig)

    def test_unexpected_cached_file(self):
        orig = self.root/'orig'
        self.install(orig, self.files)
        with patch.object(assets, 'checksums', return_value=self.hashes):
            assets.extract(orig, self.out)
            extra = self.out/'JETRADIO/OLD.AFS'
            extra.write_bytes(b'old')
            (self.out/self.stage).unlink()
            with self.assertRaisesRegex(ValueError, 'OLD.AFS'):
                assets.extract(orig, self.out)
            self.assertEqual(extra.read_bytes(), b'old')
            self.assertFalse((self.out/self.stage).exists())
            extra.unlink()
            self.assertEqual(assets.extract(orig, self.out), assets.check(self.out))

    def test_track_links_into_output(self):
        self.out.mkdir()
        target = self.out/'0GDTEX.PVR'
        (self.root/'audio').write_bytes(b'sound')
        for name in ('game track', 'audio'):
            track = self.root/name
            before = track.read_bytes()
            track.rename(target)
            track.symlink_to(target)
            with self.subTest(name=name), self.assertRaisesRegex(ValueError, 'original disc'):
                assets.extract(self.image, self.out)
            self.assertEqual(track.read_bytes(), before)
            track.unlink()
            target.rename(track)

    def test_incremental_disc(self):
        calls = []

        def unpack(args, check):
            self.assertEqual(args[:3], ['build/gdi', 'extract', self.image])
            self.assertTrue(check)
            calls.append(args[4:])
            self.install(Path(args[3]), args[4:])

        listing = ''.join(f'{len(data)}  {name}\n' for name, data in self.files.items())
        with (patch.object(assets, 'checksums', return_value=self.hashes),
              patch.object(assets.subprocess, 'check_output', return_value=listing) as ls,
              patch.object(assets.subprocess, 'run', side_effect=unpack)):
            first = assets.extract(self.image, self.out)
            index = self.out/'index.json'
            expected = index.read_bytes()
            self.assertNotIn(b'\r', expected)
            self.assertEqual(json.loads(expected)[self.stage]['members'][0]['name'], 'map.bin')
            self.assertEqual(len(calls), 1)
            stamp = index.stat().st_mtime_ns
            self.assertEqual(assets.extract(self.image, self.out), first)
            self.assertEqual(index.stat().st_mtime_ns, stamp)
            self.assertEqual(len(calls), 1)

            (self.out/self.stage).write_bytes(b'bad')
            index.write_bytes(b'bad')
            self.assertEqual(assets.extract(self.image, self.out), first)
            self.assertEqual(calls[1], [self.stage])
            self.assertEqual(index.read_bytes(), expected)

            (self.root/'game track').write_bytes(b'different data')
            self.files[self.stage] = b'bad'
            with self.assertRaisesRegex(ValueError, 'STAGE1.AFS'):
                assets.extract(self.image, self.out)
            self.assertEqual((self.out/self.stage).read_bytes(), archive())
            self.assertEqual(index.read_bytes(), expected)
            ls.return_value = listing + '128  JETRADIO/EXTRA.ADX\n'
            with self.assertRaisesRegex(ValueError, 'directory'):
                assets.extract(self.image, self.out)

    def test_reject_output_symlink(self):
        self.out.mkdir()
        (self.out/'JETRADIO').symlink_to(self.root, target_is_directory=True)
        with self.assertRaisesRegex(ValueError, 'local asset directory'):
            assets.extract(self.image, self.out)
