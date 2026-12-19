from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


class PaceTest(unittest.TestCase):
    def test_flip_work(self):
        strip = '-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections'
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / 'pace'
            subprocess.run(['cc', '-std=gnu17', '-O2', '-Wall', '-Werror',
                            '-ffunction-sections', '-fdata-sections', strip,
                            '-DNONMATCHING', '-DSHINE_SCENERY=1', '-Iengine/dc',
                            '-Isrc', '-Iexternal/shine/include',
                            '-idirafter', 'sdk/include',
                            'tests/pace_wait.c', '-o', exe], check=True)
            subprocess.run([exe], check=True)
