from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


@unittest.skipUnless(shutil.which("cc"), "host C compiler unavailable")
class StageRecordTest(unittest.TestCase):
    def test_scores_and_times(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "records"
            for flags in ([], ["-DNONMATCHING", "-DJGR_EU", "-DJGR_PAL50",
                               "-idirafter", "sdk/include"]):
                with self.subTest(flags=flags):
                    subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", *flags,
                                    "tests/records.c", "src/menu/result_records.c",
                                    "src/menu/result_progress.c", "src/menu/progress_tables.c",
                                    "src/menu/result_rank.c", "-lm", "-o", exe], check=True)
                    subprocess.run([exe], check=True)
