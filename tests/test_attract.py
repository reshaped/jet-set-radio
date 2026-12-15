from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


@unittest.skipUnless(shutil.which("cc"), "host C compiler unavailable")
class AttractTest(unittest.TestCase):
    def test_character_shuffle_and_stage_choices(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "attract"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/attract.c",
                            "src/task/attract_order.c", "src/task/stage_scripts.c",
                            "-o", exe], check=True)
            subprocess.run([exe], check=True)
