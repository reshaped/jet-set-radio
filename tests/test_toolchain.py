"""Exercise the pinned compiler bootstrap without downloading any archives."""
from hashlib import sha256
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path('tools').absolute()))
import toolchain


class ToolchainTests(unittest.TestCase):
    def setUp(self):
        mute = patch('builtins.print')
        mute.start()
        self.addCleanup(mute.stop)
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.cache = Path(tmp.name)
        self.prefix = self.cache/'sh-elf'
        self.sums = toolchain.checksums(toolchain.SUMS)

    def bootstrap(self):
        toolchain.bootstrap(self.prefix, self.cache, self.sums, 'make', 2)

    def test_source_pins(self):
        lines = toolchain.SUMS.read_text().splitlines()
        self.assertEqual(len(self.sums), 5)
        path = self.cache/'pins'
        for bad in (lines[:-1], lines + [lines[0]], ['g' + lines[0][1:]] + lines[1:]):
            path.write_text('\n'.join(bad))
            with self.assertRaises(ValueError):
                toolchain.checksums(path)

    def test_cache_requires_matching_hash(self):
        content = b'cached archive'
        pin = sha256(content).hexdigest()
        path = self.cache/'example.tar.xz'
        path.write_bytes(content)
        with patch.object(toolchain.subprocess, 'run') as curl:
            found = toolchain.archive(self.cache, 'example/example.tar.xz', pin)
        curl.assert_not_called()
        self.assertEqual(found, path)

    def test_corrupt_download_leaves_cache_intact(self):
        def download(command, check):
            command[command.index('--output') + 1].write_bytes(b'bad download')

        path = self.cache/'example.tar.xz'
        path.write_bytes(b'old copy')
        with patch.object(toolchain.subprocess, 'run', download):
            with self.assertRaisesRegex(ValueError, 'SHA-256'):
                toolchain.archive(self.cache, 'example/example.tar.xz', '0'*64)
        self.assertEqual(path.read_bytes(), b'old copy')
        self.assertEqual(list(self.cache.iterdir()), [path])

    def test_refuse_unknown_installation(self):
        self.prefix.mkdir()
        marker = self.prefix/'request.txt'
        for request in ('', 'another compiler'):
            if request:
                marker.write_text(request)
            with self.assertRaisesRegex(ValueError, 'unexpected toolchain'):
                self.bootstrap()
            self.assertEqual(marker.read_text() if marker.exists() else '', request)
        marker.write_text(toolchain.receipt(self.sums))
        with self.assertRaisesRegex(ValueError, 'incomplete toolchain'):
            self.bootstrap()

    def test_receipt_tracks_libgcc_flags(self):
        with patch.dict('os.environ', clear=True) as env:
            default = toolchain.receipt(self.sums)
            env['CFLAGS_FOR_TARGET'] = ''
            empty = toolchain.receipt(self.sums)
            env['CFLAGS_FOR_TARGET'] = '-Os'
            optimized = toolchain.receipt(self.sums)
        self.assertEqual(len({default, empty, optimized}), 3)

    def test_build_order_and_isolation(self):
        calls = []

        def record(command, *, cwd, env, **kwargs):
            self.assertNotIn('MAKEFLAGS', env)
            self.assertNotIn('REGION', env)
            self.assertEqual(Path(env['PATH'].split(':')[0]), self.prefix/'bin')
            calls.append([str(arg) for arg in command])

        with patch.dict('os.environ', MAKEFLAGS='--jobs=40', REGION='us'), \
                patch.object(toolchain.subprocess, 'run', record), \
                (self.cache/'build.log').open('w') as log:
            toolchain.build(self.cache, self.prefix, 'gmake', 2, log)
        self.assertIn('--enable-plugins', calls[0])
        self.assertIn('--enable-lto', calls[3])
        self.assertIn(f'--with-debug-prefix-map={self.cache}=.', calls[3])
        self.assertIn('--with-cpu=m4-single-only', calls[3])
        self.assertIn('--with-endian=little', calls[3])
        self.assertEqual(calls[4][-2:], ['all-gcc', 'configure-target-libgcc'])
        self.assertIn('libgcc_tm.h', calls[5])
        self.assertIn('all-target-libgcc', calls[6])
        self.assertEqual(calls[7][:2], ['gmake', '-j1'])

    def test_incomplete_install_is_never_published(self):
        def build(work, prefix, make, jobs, log):
            prefix.mkdir()
            (prefix/'incomplete').touch()

        with patch.object(toolchain, 'archive', return_value=self.cache/'sample'), \
                patch.object(toolchain, 'build', build), \
                patch.object(toolchain.shutil, 'which', return_value='/usr/bin/cc'), \
                patch.object(subprocess, 'run'):
            with self.assertRaisesRegex(ValueError, 'incomplete toolchain'):
                self.bootstrap()
        self.assertFalse(self.prefix.exists())
        self.assertEqual(list(self.cache.iterdir()), [self.cache/'build.log'])

    def test_probe_runs_after_relocation_before_publication(self):
        tools = self.cache/'tools'
        tools.mkdir()
        prefix = tools/'sh-elf'
        configured = None

        def build(work, path, make, jobs, log):
            nonlocal configured
            self.assertEqual(make, str(Path.cwd()/'gmake'))
            configured = path
            path.mkdir()
            (path/'driver').touch()

        def probe(path):
            self.assertTrue(path.is_relative_to(tools))
            self.assertFalse(configured.exists())
            self.assertFalse(prefix.exists())
            self.assertTrue((path/'driver').exists())

        with (patch.object(toolchain, 'archive', return_value=self.cache/'sample'),
              patch.object(toolchain, 'build', build),
              patch.object(toolchain, 'check_install', side_effect=probe) as check,
              patch.object(toolchain.shutil, 'which', side_effect=lambda name: name),
              patch.object(subprocess, 'run')):
            toolchain.bootstrap(prefix, self.cache, self.sums, './gmake', 2)
            check.assert_called_once()
        self.assertTrue((prefix/'driver').exists())

    def test_non_executable_tool_is_rejected(self):
        driver = self.prefix/'bin/sh-elf-gcc'
        driver.parent.mkdir(parents=True)
        driver.write_bytes(b'without execute permission')
        driver.chmod(0o644)
        with self.assertRaisesRegex(ValueError, 'sh-elf-gcc: not executable'):
            toolchain.check_install(self.prefix)

    def test_existing_toolchain_needs_no_download(self):
        self.prefix.mkdir()
        (self.prefix/'request.txt').write_text(toolchain.receipt(self.sums))
        with patch.object(toolchain, 'check_install') as check, \
                patch.object(toolchain, 'archive') as fetch:
            self.bootstrap()
        check.assert_called_once_with(self.prefix)
        fetch.assert_not_called()


if __name__ == '__main__':
    unittest.main()
