from pathlib import Path
import subprocess
import tempfile
import unittest


class PreferenceTest(unittest.TestCase):
    def test_system_files(self):
        with tempfile.TemporaryDirectory() as directory:
            exe = Path(directory) / "preferences"
            for region in ("US", "EU", "JP"):
                with self.subTest(region=region):
                    subprocess.run([
                        "cc", "-std=c99", "-O2", "-DNONMATCHING", "-DDREAMCAST",
                        "-DMACHINE_H", f"-DJGR_{region}", "-Isrc", "-Iengine/dc",
                        "-idirafter", "sdk/include", "tests/preferences.c",
                        "engine/dc/preferences.c", "src/save/files.c", "src/save/metadata.c",
                        "src/save/labels.c", "src/save/shuffle.c", "src/save/storage.c",
                        "src/save/image.c", "sdk/shinobi/vmsutil.c", "-o", exe,
                    ], check=True)
                    subprocess.run([exe], check=True)
