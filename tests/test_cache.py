from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


class CacheTest(unittest.TestCase):
    @unittest.skipUnless(shutil.which('cc'), 'host C compiler unavailable')
    def test_counter_pairs(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / 'cache'
            subprocess.run(['cc', '-std=c99', '-O2', '-Iengine/dc', 'tests/port_cache.c',
                            '-o', exe], check=True)
            subprocess.run([exe], check=True)
