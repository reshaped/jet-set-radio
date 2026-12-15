from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

GC_SECTIONS = "-Wl,-dead_strip" if sys.platform == "darwin" else "-Wl,--gc-sections"


@unittest.skipUnless(shutil.which("cc"), "host C compiler unavailable")
class MessageTest(unittest.TestCase):
    def test_control_codes_and_timing(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "message"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "-fno-builtin",
                            "-ffunction-sections", GC_SECTIONS, "tests/message.c",
                            "src/hud/message.c", "-o", exe], check=True)
            subprocess.run([exe], check=True)
