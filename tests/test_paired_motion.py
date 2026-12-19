from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest


@unittest.skipUnless(shutil.which("cc"), "host C compiler unavailable")
class PairedMotionTest(unittest.TestCase):
    def test_pose_lifetime_and_pedestrian_frames(self):
        linker = "-Wl,-dead_strip" if sys.platform == "darwin" else "-Wl,--gc-sections"
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "paired_motion"
            subprocess.run(["cc", "-std=gnu17", "-O3", "-ffast-math", "-ffunction-sections",
                            linker, "-DNONMATCHING", "-DSHINE_SCENERY=1", "-Isrc",
                            "-Iengine/dc", "-Isdk", "-isystem", "external/sh4zam/include",
                            "-idirafter", "sdk/include", "tests/paired_motion.c",
                            "external/sh4zam/source/sw/shz_xmtrx_sw.c",
                            "-lm", "-o", exe], check=True)
            subprocess.run([exe], check=True, timeout=10)
