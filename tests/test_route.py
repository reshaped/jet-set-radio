from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


class RouteTest(unittest.TestCase):
    def test_live_route(self):
        for flags in ([], ['-DJGR_PAL50']):
            with self.subTest(flags=flags):
                self.run_route(flags)

    def run_route(self, flags):
        strip = '-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections'
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / 'route'
            obj = Path(folder) / 'route.o'
            cc = ['cc', '-std=gnu17', '-O2', '-Wall', '-Werror', *flags,
                  '-ffunction-sections', '-fdata-sections',
                  '-DNONMATCHING', '-DSHINE_SCENERY=1', '-DSHINE_WORLD_TEST',
                  '-Iengine/dc', '-Isrc', '-Iexternal/shine/include',
                  '-idirafter', 'sdk/include']
            # Read the controller as the console does, with host math for the game.
            subprocess.run([*cc, '-DDREAMCAST', '-c', 'engine/dc/route.c',
                            '-o', obj], check=True)
            subprocess.run([*cc, strip, obj, 'tests/route.c',
                            'engine/dc/pace.c', 'engine/dc/preferences.c',
                            'engine/dc/meter.c', 'engine/dc/cache.c', 'engine/dc/profile.c',
                            '-o', exe], check=True)
            subprocess.run([exe], check=True)
