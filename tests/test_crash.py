"""Exercise the console crash report with simulated RAM and scanout."""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest


class CrashTest(unittest.TestCase):
    def test_report_and_watchdog(self):
        with tempfile.TemporaryDirectory() as folder:
            binary = Path(folder) / "crash"
            subprocess.run([os.environ.get("CC", "cc"), "-std=gnu17", "-O3",
                            "-Wall", "-Wextra", "-Werror", "-DNONMATCHING",
                            "-Isrc", "-Iexternal/shine/include",
                            "-idirafter", "sdk/include",
                            "tests/port_crash.c", "-o", binary], check=True)
            subprocess.run([binary], check=True, timeout=10)
