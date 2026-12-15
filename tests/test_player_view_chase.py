from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


@unittest.skipUnless(shutil.which("cc"), "host C compiler unavailable")
class PlayerViewChaseTest(unittest.TestCase):
    def test_chase_position_and_aim(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "player_view_chase"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/player_view_chase.c",
                            "src/camera/player_view_chase.c", "src/task/math.c",
                            "-lm", "-o", exe], check=True)
            subprocess.run([exe], check=True)
