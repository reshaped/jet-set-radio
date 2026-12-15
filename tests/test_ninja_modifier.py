from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


class NinjaModifierTest(unittest.TestCase):
    @unittest.skipUnless(shutil.which('cc'), 'host C compiler unavailable')
    def test_paired_lists(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / 'modifier'
            subprocess.run(['cc', '-std=gnu17', '-O2', '-ffast-math', '-fno-strict-aliasing',
                            '-DNONMATCHING', '-isystem', 'external/sh4zam/include',
                            '-Isdk', '-idirafter', 'sdk/include',
                            'tests/ninja_modifier.c', '-o', exe], check=True)
            subprocess.run([exe], check=True)
