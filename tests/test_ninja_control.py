from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path('tools').absolute()))
import build
import native

SOURCE = Path('sdk/ninja/njControl.c')


class NinjaControlTest(unittest.TestCase):
    @unittest.skipUnless(shutil.which('cc'), 'host C compiler unavailable')
    def test_settings(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / 'control'
            subprocess.run(['cc', '-std=c99', '-O2', '-Isdk/include', '-Isdk',
                            'tests/ninja_control.c', SOURCE, '-o', exe], check=True)
            subprocess.run([exe], check=True)

    def test_alignment_preserves_shc_output(self):
        before = b'  RTS\n  FMOV.S FR3,@R3\n'
        pool = b'L1:\n  .RES.W 1\n  .DATA.L __nj_depth_range_\n'
        aligned = before + b'  .ALIGN 4\n  .RES.W 1\n' + pool
        native.check_pool_layout(before + pool, aligned)
        for bad in (aligned.replace(b'FR3', b'FR2'), aligned.replace(b'L1:', b'L2:'),
                    aligned.replace(b'.RES.W 1', b'.RES.W 2'), aligned + b'  NOP\n',
                    aligned[:aligned.index(b'.DATA.L')]):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                native.check_pool_layout(before + pool, bad)
        self.assertEqual(build.code_kind(SOURCE), 'layout')
