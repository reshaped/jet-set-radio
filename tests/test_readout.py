from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


@unittest.skipUnless(shutil.which("cc"), "host C compiler unavailable")
class ReadoutTest(unittest.TestCase):
    def test_pages_and_hud_bounds(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "readout"
            for flags in ([], ["-DJGR_PAL50"]):
                with self.subTest(flags=flags):
                    subprocess.run(["cc", "-std=c99", "-O2", *flags, "-DNONMATCHING",
                                    "-Iengine/dc", "-Iexternal/shine/include",
                                    "-idirafter", "sdk/include", "tests/readout.c",
                                    "engine/dc/readout.c", "engine/dc/font.c", "-o", exe], check=True)
                    subprocess.run([exe], check=True)
