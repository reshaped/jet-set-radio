"""Run Ninja's toon strip writers against an ordinary host buffer."""
from pathlib import Path
import subprocess
import tempfile
import unittest


class NinjaToonTest(unittest.TestCase):
    def test_lighting_boundary(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / 'toon'
            subprocess.run(['cc', '-std=gnu17', '-O2', '-ffast-math', '-fno-strict-aliasing',
                            '-DNONMATCHING', '-DDREAMCAST', '-DNINJA_ZAM_H',
                            '-DMACHINE_H', '-Dprefetch(p)=', '-isystem', 'external/sh4zam/include',
                            '-Isdk', '-idirafter', 'sdk/include', 'tests/ninja_toon.c',
                            'sdk/ninja/njCnkPolygonE_jgr.c', 'sdk/ninja/njCnkTextureE_jgr.c',
                            '-o', exe], check=True)
            subprocess.run([exe], check=True)
