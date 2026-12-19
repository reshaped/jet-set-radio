from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


@unittest.skipUnless(shutil.which("cc"), "host C compiler unavailable")
class TaskSiblingsTest(unittest.TestCase):
    def test_update_matrices(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "siblings"

            def trace(shine):
                subprocess.run(["cc", "-std=gnu17", "-O2", "-DNONMATCHING",
                                f"-DSHINE_SCENERY={shine}", "-fpack-struct=4",
                                "-Isrc", "-Iengine/dc", "-isystem", "external/sh4zam/include",
                                "-idirafter", "sdk/include", "tests/task_siblings.c",
                                "external/sh4zam/source/sw/shz_xmtrx_sw.c",
                                "-lm", "-o", exe], check=True)
                return subprocess.check_output([exe], timeout=10)

            self.assertEqual(trace(0), trace(1))
