from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


@unittest.skipUnless(shutil.which("cc"), "host C compiler unavailable")
class RuntimeTest(unittest.TestCase):
    def test_global_registration_and_partial_array_cleanup(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "cpp_runtime"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/cpp_runtime.c",
                            "src/system/cpp_static.c", "src/system/cpp_runtime.c",
                            "-o", exe], check=True)
            subprocess.run([exe], check=True)
