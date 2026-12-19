"""Failure paths for local disc setup, linking and enhanced disc publication."""
import fcntl
from hashlib import sha256
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import Mock, patch
from zipfile import ZipFile

sys.path.insert(0, str(Path('tools').absolute()))
import dc
import disc
import native
import regions
import rof
import sh_elf


def raw_track(bad_row=False):
    # Minimal root directory and one sector per program.
    track = bytearray(24 * 2352)

    def sector(n):
        pos = 2352 * n + 16
        return memoryview(track)[pos:pos + 2048]

    def record(row, number, size, name):
        row[0] = (34 + len(name)) & ~1
        row[2:6] = (45000 + number).to_bytes(4, 'little')
        row[10:14] = size.to_bytes(4, 'little')
        row[32] = len(name)
        row[33:33 + len(name)] = name
        return row[0]

    sector(0)[64:80] = disc.RELEASE.signature
    sector(0)[96:108] = b'1ST_READ.BIN'
    sector(16)[:7] = b'\x01CD001\x01'
    record(sector(16)[156:], 18, 2048, b'\0')
    cursor = 0
    for i, name in enumerate(disc.DIGESTS, 19):
        cursor += record(sector(18)[cursor:], i, len(name), (name + ';1').encode())
        sector(i)[:len(name)] = name.encode()
    if bad_row:
        sector(18)[cursor] = 12
    return track


class DiscTest(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.root = Path(work.name)

    def test_zip(self):
        archive = self.root/'fixture.zip'
        digests = {key: sha256(key.encode()).hexdigest() for key in disc.DIGESTS}
        with patch.object(disc, 'DIGESTS', digests):
            with ZipFile(archive, 'w') as out:
                out.writestr('track03.bin', raw_track())
            self.assertEqual(disc.read_programs(archive), {key: key.encode() for key in digests})
            changed = raw_track()
            changed[19 * 2352 + 16] ^= 1
            with ZipFile(archive, 'w') as out:
                out.writestr('track03.bin', changed)
            with self.assertRaisesRegex(ValueError, 'differs'):
                disc.read_programs(archive)
            with ZipFile(archive, 'w') as out:
                out.writestr('track03.bin', raw_track(bad_row=True))
            with self.assertRaisesRegex(ValueError, 'directory record'):
                disc.read_programs(archive)

    def test_digest_set(self):
        for release in regions.RELEASES.values():
            with self.subTest(region=release.region):
                self.assertEqual(set(disc.checksums(release.sums, release)), set(release.programs))
                first, *others = release.sums.read_text().splitlines()
                path = self.root/'checksums'
                for rows in ([], others, [first, first, *others], [first[1:], *others]):
                    path.write_text('\n'.join(rows))
                    with self.assertRaises(ValueError):
                        disc.checksums(path, release)

    def test_regional_zip(self):
        archive = self.root/'fixture.zip'
        for region in ('eu', 'jp'):
            release = regions.RELEASES[region]
            files = {name: name.encode() for name in release.programs}
            digests = {name: sha256(data).hexdigest() for name, data in files.items()}
            with (self.subTest(region=region), patch.object(disc, 'RELEASE', release),
                  patch.object(disc, 'DIGESTS', digests)):
                with ZipFile(archive, 'w') as out:
                    out.writestr('track03.bin', raw_track())
                self.assertEqual(disc.read_programs(archive), files)
            with self.assertRaisesRegex(ValueError, f'REGION={region}'):
                disc.read_programs(archive)

    def test_setup_uses_the_project_manifest(self):
        out = self.root/'orig'
        out.mkdir()
        for name in disc.DIGESTS:
            (out/name).write_bytes(b'local')
        digest = sha256(b'local').hexdigest()
        (self.root/'SHA256SUMS').write_text(''.join(f'{digest}  {name}\n' for name in disc.DIGESTS))
        result = subprocess.run([sys.executable, disc.__file__], cwd=self.root, capture_output=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn(b'differs from MK-51058', result.stderr)

    @unittest.skipUnless(shutil.which('cc'), 'host C compiler unavailable')
    def test_gdi_volume_and_directory_records(self):
        tool = self.root/'gdi'
        subprocess.run(['cc', '-std=c99', 'tools/gdi/main.c', 'tools/gdi/gdi.c', '-o', tool], check=True)
        descriptor = self.root/'test.gdi'
        lines = b'3\r\n1 0 4 2048 first 0\r\n2 1 0 2352 audio 0\r\n3 45000 4 2048 data 0\r\n'
        descriptor.write_bytes(lines)
        (self.root/'first').write_bytes(bytes(2048))
        (self.root/'audio').write_bytes(bytes(2352))

        # One ISO volume with little- and big-endian path tables and an
        # empty root directory. The parent of the root is the root itself.
        def paired(n, size):
            return n.to_bytes(size, 'little') + n.to_bytes(size, 'big')

        image = bytearray(21 * 2048)
        pvd = memoryview(image)[16*2048:17*2048]
        pvd[:7] = b'\x01CD001\x01'
        pvd[80:88] = paired(21, 4)
        pvd[120:132] = paired(1, 2) * 2 + paired(2048, 2)
        pvd[132:140] = paired(10, 4)
        pvd[140:144] = (45018).to_bytes(4, 'little')
        pvd[148:152] = (45019).to_bytes(4, 'big')
        image[17*2048:17*2048+7] = b'\xffCD001\x01'
        for i, order in enumerate(('little', 'big'), start=18):
            path = b'\x01\x00' + (45020).to_bytes(4, order) + (1).to_bytes(2, order)
            image[i*2048:i*2048+8] = path
        entry = bytearray(34)
        entry[0] = 34
        entry[2:18] = paired(45020, 4) + paired(2048, 4)
        entry[25] = 2
        entry[28:33] = paired(1, 2) + b'\x01'
        pvd[156:190] = entry
        image[20*2048:20*2048+68] = entry * 2
        image[20*2048+67] = 1
        data = self.root/'data'
        data.write_bytes(image)
        command = [tool, 'map', descriptor]
        self.assertIn(b'45020', subprocess.check_output(command))
        for bad_count in [b'3\rjunk', b'3\x00junk']:
            descriptor.write_bytes(bad_count + lines[1:])
            self.assertNotEqual(subprocess.run(command, capture_output=True).returncode, 0)
        descriptor.write_bytes(lines)
        for offset, replacement in [(16*2048+124, paired(2, 2)), (20*2048+28, paired(2, 2)),
                                    (20*2048+34+10, paired(4096, 4))]:
            changed = image.copy()
            changed[offset:offset+len(replacement)] = replacement
            data.write_bytes(changed)
            self.assertNotEqual(subprocess.run(command, capture_output=True).returncode, 0)

    def test_reject_changed_binary_before_reading_disc(self):
        with patch.object(dc, 'OUT', self.root):
            (dc.OUT/'manifest.json').write_text(json.dumps({
                'base': disc.DIGESTS[dc.PROGRAM], 'sha256': sha256(b'original').hexdigest()}))
            (dc.OUT/dc.PROGRAM).write_bytes(b'truncated')
            with self.assertRaisesRegex(ValueError, 'manifest'):
                dc.rebuild(self.root/'absent.gdi')

    def test_extract_original_programs_and_game_assets(self):
        gdi = self.root/'original.gdi'
        gdi.write_text('3\n')
        programs = {name: name.encode() for name in disc.DIGESTS}
        digests = {name: sha256(data).hexdigest() for name, data in programs.items()}

        def unpack(command, check):
            self.assertEqual(command[:3], ['build/gdi', 'extract', gdi])
            self.assertTrue(check)
            for name in command[4:]:
                (command[3]/name).write_bytes(programs[name])

        with (patch.object(dc, 'OUT', self.root/'dc'), patch.object(disc, 'DIGESTS', digests),
              patch.object(subprocess, 'run', side_effect=unpack),
              patch.object(dc.assets, 'extract', return_value={}) as prepare,
              patch.object(disc, 'install') as install, patch('builtins.print')):
            dc.extract(gdi)
            prepare.assert_called_once_with(gdi)
            install.assert_called_once_with(programs)
            programs[dc.PROGRAM] += b'changed'
            with self.assertRaisesRegex(ValueError, 'differs'):
                dc.extract(gdi)
            self.assertEqual(install.call_count, 1)

    def test_boot_fits_retail_sectors(self):
        listing = '547498 1502 3075648 1ST_READ.BIN (boot)'
        with patch.object(subprocess, 'check_output', return_value=listing) as survey:
            self.assertEqual(dc.layout('disc', 1502 * 2048), (547498, {}))
            self.assertEqual(dc.layout('disc', 1501 * 2048), (547499, {}))
            self.assertEqual(dc.layout('disc', 1), (548999, {}))
            for invalid in (0, -1, 2957 * 2048 + 1):
                with self.assertRaisesRegex(ValueError, 'boot size'):
                    dc.layout('disc', invalid)
            survey.return_value = listing.replace('547498', '547497')
            with self.assertRaisesRegex(ValueError, 'boot extent'):
                dc.layout('disc', 1)
            survey.return_value = listing.replace(' (boot)', '')
            with self.assertRaisesRegex(ValueError, 'unrecognized boot'):
                dc.layout('disc', 1)

    def test_publish_only_after_disc_readback(self):
        gdi = self.root/'original.gdi'
        gdi.write_text('3\n')
        program = b'GCC image'
        digests = {name: sha256(name.encode()).hexdigest()
                   for name in (*disc.DIGESTS, 'OTHER.BIN')}
        rebuilt = {name: name.encode() for name in digests}
        rebuilt[dc.PROGRAM] = program
        archive = self.root/'STAGECHK.AFS'
        archive.write_bytes(b'original AFS plus SHNW')
        stage = 'JETRADIO/STAGECHK.AFS'
        report = dict(base=digests[dc.PROGRAM], sha256=sha256(program).hexdigest(),
                      shine_worlds=dc.assets.file_hash(archive))
        (self.root/'manifest.json').write_text(json.dumps(report))
        (self.root/dc.PROGRAM).write_bytes(program)
        dest = self.root/'disc'
        dest.mkdir()
        (dest/'.generated').touch()
        previous = dest/'old.gdi'
        previous.write_bytes(b'previous')

        def run(command, check):
            tool, action, image, folder, *names = command
            self.assertEqual(tool, 'build/gdi')
            self.assertTrue(check)
            folder.mkdir()
            if action == 'rebuild':
                boot = folder.parent/dc.PROGRAM
                self.assertEqual(boot.read_bytes(), program)
                self.assertEqual(names, ['--replace', dc.PROGRAM, boot,
                                         '--place', dc.PROGRAM, '548999',
                                         '--replace', stage, archive,
                                         '--place', stage, '45039'])
                (folder/'new.gdi').write_text('3\n')
            elif image == gdi:
                self.assertEqual(set(names), digests.keys())
                for name in names:
                    (folder/name).write_bytes(name.encode())
            else:
                self.assertEqual(set(names), rebuilt.keys())
                for name in names:
                    (folder/name).write_bytes(rebuilt[name])

        with (patch.object(dc, 'OUT', self.root), patch.object(disc, 'DIGESTS', digests),
              patch.object(subprocess, 'run', side_effect=run),
              patch.object(dc, 'layout', return_value=(548999, {})),
              patch.object(dc, 'SHINE_SCENERY', '1'),
              patch.object(dc, 'extents', return_value=({dc.PROGRAM: (548998, 1)}, 1)) as survey,
              patch.object(dc.assets, 'extract', return_value={}) as prepare,
              patch.object(dc.assets, 'check') as readback, patch('builtins.print')):
            with patch.object(dc.assets, 'file_hash', return_value='stale'):
                with self.assertRaisesRegex(ValueError, 'differs from the linked'):
                    dc.rebuild(gdi)
            with self.assertRaisesRegex(ValueError, 'unexpected sectors'):
                dc.rebuild(gdi)
            self.assertEqual(previous.read_bytes(), b'previous')
            prepare.assert_called_once_with(gdi)
            readback.assert_not_called()
            survey.return_value = ({dc.PROGRAM: (548999, 1)}, 1)
            with self.assertRaisesRegex(ValueError, 'STAGECHK.AFS at unexpected sectors'):
                dc.rebuild(gdi)
            survey.return_value = ({dc.PROGRAM: (548999, 1), stage: (45039, 1)}, 1)
            with patch.dict(rebuilt, {'OTHER.BIN': b'changed'}):
                with self.assertRaisesRegex(ValueError, 'OTHER.BIN changed'):
                    dc.rebuild(gdi)
            self.assertEqual(previous.read_bytes(), b'previous')
            readback.assert_not_called()
            readback.side_effect = ValueError('changed stage')
            with self.assertRaisesRegex(ValueError, 'changed stage'):
                dc.rebuild(gdi)
            self.assertEqual(previous.read_bytes(), b'previous')
            readback.side_effect = None
            dc.rebuild(gdi)
            self.assertEqual(readback.call_args.args[0].name, 'new.gdi')
            self.assertEqual(readback.call_args.kwargs['overrides'], {stage: report['shine_worlds']})
            self.assertTrue((dest/'new.gdi').exists())
            self.assertFalse(previous.exists())

    def test_layout_requires_free_extent(self):
        listing = """45039 1455 unreferenced
546043 1372 2808036 2_DP.BIN
547415 2 2578 DP2.INI
547417 8 14856 MAIGO.BIN
547425 8 14856 SG_DPLDR.BIN
547433 65 131104 YOMIKOMICHU.PVR
547498 1502 3075648 1ST_READ.BIN (boot)"""
        with patch.object(subprocess, 'check_output', return_value=listing) as survey:
            start, moves = dc.layout('disc', 1502 * 2048 + 1)
            self.assertEqual(start, 547497)
            self.assertEqual(moves['YOMIKOMICHU.PVR'], 46429)
            survey.return_value = listing.replace('1455', '1454')
            with self.assertRaisesRegex(ValueError, 'layout'):
                dc.layout('disc', 1502 * 2048 + 1)

    def test_jp_layout(self):
        listing = """45037 8795 unreferenced
545398 1770 3623364 2_DP.BIN
547168 2 2151 DP2.INI
547170 8 14856 MAIGO.BIN
547178 8 14856 SG_DPLDR.BIN
547186 65 131104 YOMIKOMICHU.PVR
547251 65 131104 YOMIKOMICHU_E.PVR
547316 65 131104 YOMIKOMICHU_F.PVR
547381 65 131104 YOMIKOMICHU_G.PVR
547446 65 131104 YOMIKOMICHU_S.PVR
547511 1489 3049376 1ST_READ.BIN (boot)"""
        with (patch.object(dc, 'RELEASE', regions.RELEASES['jp']),
              patch.object(subprocess, 'check_output', return_value=listing)):
            self.assertEqual(dc.layout('disc', 3049376), (547511, {}))
            start, moves = dc.layout('disc', 1490 * 2048)
            self.assertEqual(start, 547510)
            self.assertEqual(moves['YOMIKOMICHU_S.PVR'], 47085)

    def test_eu_layout(self):
        listing = """45046 17413 unreferenced
545822 1505 3081984 JET.BIN
547327 1506 3082976 JET_PAL.BIN
548833 167 341696 1ST_READ.BIN (boot)"""
        with (patch.object(dc, 'RELEASE', regions.RELEASES['eu']),
              patch.object(subprocess, 'check_output', return_value=listing) as survey):
            start, moves = dc.layout('disc', 3000000)
            self.assertEqual(start, 547535)
            self.assertEqual(moves, {'JET.BIN': 45046, 'JET_PAL.BIN': 46551})
            for bad in (listing.replace('17413', '3010'), listing.replace('547327', '547326')):
                survey.return_value = bad
                with self.assertRaisesRegex(ValueError, 'layout'):
                    dc.layout('disc', 3000000)

    def test_eu_mode_selects_program_and_manifest(self):
        release = regions.RELEASES['eu']
        digests = disc.checksums(release.sums, release)
        program = b'GCC image'
        (self.root/dc.PROGRAM).write_bytes(program)
        for mode, game in [('50', 'JET_PAL.BIN'), ('60', 'JET.BIN')]:
            with (self.subTest(mode=mode), patch.object(regions, 'PAL', mode),
                  patch.object(dc, 'RELEASE', release), patch.object(disc, 'DIGESTS', digests),
                  patch.object(dc, 'OUT', self.root)):
                self.assertEqual(release.port_dir, Path('build/dc/eu')/mode)
                self.assertEqual(release.game, game)
                for other in digests.keys() - {game}:
                    report = {'base': digests[other], 'sha256': sha256(program).hexdigest()}
                    (self.root/'manifest.json').write_text(json.dumps(report))
                    with self.assertRaisesRegex(ValueError, 'manifest'):
                        dc.rebuild(self.root/'absent.gdi')

    def test_reject_input_track_inside_generated_disc(self):
        image = self.root/'old.gdi'
        image.write_text('1\n1 0 4 2352 "disc/data track.bin" 0\n')
        with self.assertRaisesRegex(ValueError, 'original'):
            dc.check_input(image, self.root/'disc')

    def test_descriptor_link_and_optional_track_offset(self):
        image = self.root/'disc.gdi'
        image.write_text('1\n1 0 4 2352 "data track.bin"\n')
        dest = self.root/'disc'
        dest.mkdir()
        dc.check_input(image, dest)
        (dest/'input.gdi').symlink_to(image)
        with self.assertRaisesRegex(ValueError, 'original'):
            dc.check_input(dest/'input.gdi', dest)
        (self.root/'data track.bin').symlink_to(dest/'output.bin')
        with self.assertRaisesRegex(ValueError, 'original'):
            dc.check_input(image, dest)

    def test_track_depends_on_directory_link_in_output(self):
        dest = self.root/'disc'
        dest.mkdir()
        (dest/'tracks').symlink_to(self.root, target_is_directory=True)
        (self.root/'data.bin').write_bytes(b'data')
        (self.root/'alias.bin').symlink_to('disc/tracks/data.bin')
        image = self.root/'original.gdi'
        for name in ('disc/tracks/data.bin', 'alias.bin'):
            image.write_text(f'1\n1 0 4 2352 "{name}" 0\n')
            with self.subTest(name=name), self.assertRaisesRegex(ValueError, 'original'):
                dc.check_input(image, dest)

    def test_publish_requires_a_regular_marker(self):
        dest, staging = self.root/'disc', self.root/'new'
        dest.mkdir()
        staging.mkdir()
        (dest/'important').write_text('keep')
        (dest/'.generated').symlink_to('important')
        with self.assertRaisesRegex(ValueError, 'overwrite'):
            dc.publish(staging, dest)
        self.assertEqual((dest/'important').read_text(), 'keep')

    def test_publish_recovers_previous_disc(self):
        dest = self.root/'disc'
        dest.mkdir()
        (dest/'important').write_text('keep')
        with self.assertRaisesRegex(ValueError, 'overwrite'):
            dc.publish(self.root/'missing', dest)
        (dest/'.generated').touch()
        staging = self.root/'new'
        staging.mkdir()
        rename = Path.rename

        def fail_install(path, target):
            # Another publisher must wait during both renames and rollback.
            with dest.with_suffix('.lock').open('a') as other:
                with self.assertRaises(BlockingIOError):
                    fcntl.flock(other, fcntl.LOCK_EX | fcntl.LOCK_NB)
            if path == staging:
                self.assertTrue(dest.with_suffix('.previous').exists())
                raise OSError('publish error')
            return rename(path, target)

        with patch.object(Path, 'rename', fail_install), self.assertRaisesRegex(OSError, 'publish error'):
            dc.publish(staging, dest)
        self.assertEqual((dest/'important').read_text(), 'keep')
        with dest.with_suffix('.lock').open('a') as other:
            fcntl.flock(other, fcntl.LOCK_EX | fcntl.LOCK_NB)


class LinkValidationTest(unittest.TestCase):
    def test_word_must_be_emitted_and_disjoint(self):
        section = rof.Section(16, 4, True)
        section.write(4, bytes(12))
        section.relocs[8] = ('external', 0)
        for offset in range(14):
            if offset in (4, 12):
                section.check_site(offset)
            else:
                with self.assertRaises(ValueError):
                    section.check_site(offset)

    def test_short_elf(self):
        with self.assertRaises(ValueError):
            sh_elf.Object(b'\x7fELF\1\1\1')

    def test_s_records(self):
        with tempfile.TemporaryDirectory() as work:
            path = Path(work)/'program.mot'
            end = 'S9030000FC\n'
            count = 'S5030001FB\n'
            data = 'S1051234ABCD3C\n'
            path.write_text(data + count + end)
            self.assertEqual(native.motorola(path), {0x1234: 0xab, 0x1235: 0xcd})
            for bad in ('S', 'S101FE\n' + end, 'S901FE\n', count + end, data + count * 2 + end):
                path.write_text(bad)
                with self.assertRaises(ValueError):
                    native.motorola(path)

    def test_dependencies_cannot_truncate_source(self):
        wrapper = Path('build/cw/mwccwrap.exe').resolve()
        if not wrapper.is_file() or not native.WIBO.is_file():
            self.skipTest('local CodeWarrior host unavailable')
        with tempfile.TemporaryDirectory() as work:
            source = Path(work)/'input.c'
            source.write_text('int x;\n')
            os.link(source, source.parent/'alias.c')
            for output in ('input.c', 'alias.c'):
                result = subprocess.run([native.WIBO, wrapper, '-M', '-o', output, 'input.c'],
                                        cwd=work, capture_output=True)
                self.assertNotEqual(result.returncode, 0)
                self.assertIn(b'overwrite source', result.stderr)
                self.assertEqual(source.read_text(), 'int x;\n')
