from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
RELEASES = {
    'us': (),
    'eu60': ('-DJGR_EU',),
    'eu50': ('-DJGR_EU', '-DJGR_PAL50'),
    'jp': ('-DJGR_JP',),
}


@unittest.skipUnless(shutil.which('cc'), 'host C compiler unavailable')
class RegionalGameTest(unittest.TestCase):
    def check(self, name, *sources, port=False):
        gc = '-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections'
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / name
            for region, flags in RELEASES.items():
                with self.subTest(region=region):
                    if port:
                        flags = (*flags, '-DNONMATCHING', '-Iengine/dc', '-idirafter', 'sdk/include')
                    subprocess.run(['cc', '-std=gnu17', '-O2', '-Isrc', *flags,
                                    '-ffunction-sections', '-fdata-sections', gc,
                                    f'tests/{name}.c', *sources, '-lm', '-o', exe],
                                   cwd=ROOT, check=True)
                    subprocess.run([exe], check=True, timeout=10)

    def test_input_message_lifetime_and_trick_labels(self):
        self.check('regional_game', 'src/event/script_message.c', 'src/hud/trick_name.c',
                   'src/player/player_input.c')

    def test_demo_and_gameplay_camera_cuts(self):
        for port in (False, True):
            with self.subTest(port=port):
                self.check('regional_camera', 'src/event/demo_camera.c',
                           'src/camera/camera_apply.c', 'src/motion/evaluate_camera.c',
                           port=port)

    def test_music_selection(self):
        self.check('regional_music', 'src/sound/music/choose_music.c', 'src/sound/music/music_group.c',
                   'src/sound/music/stage_music.c', 'src/sound/music/stream.c', 'src/sound/music/stream_start.c')
