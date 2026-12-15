from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


@unittest.skipUnless(shutil.which('cc'), 'host C compiler unavailable')
class SelectorTest(unittest.TestCase):
    def test_pal_menu(self):
        sources = ['assets', 'filenames', 'input', 'state', 'session', 'update', 'steps', 'fade', 'frame']
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / 'selector'
            subprocess.run(['cc', '-std=gnu17', '-O2', '-Wall', '-Wextra', '-Werror',
                            '-Isrc', '-DJGR_EU', '-DJGR_SELECTOR', 'tests/selector.c',
                            *(Path('src/selector') / (s + '.c') for s in sources),
                            '-o', exe], check=True)
            subprocess.run([exe], check=True)
