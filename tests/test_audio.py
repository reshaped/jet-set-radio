from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


@unittest.skipUnless(shutil.which("cc"), "host C compiler unavailable")
class AudioTest(unittest.TestCase):
    def check(self, name, *units):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / name
            for flags in ([], ["-DNONMATCHING", "-idirafter", "sdk/include"]):
                with self.subTest(flags=flags):
                    subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", *flags,
                                    f"tests/{name}.c",
                                    *(f"src/sound/{unit}.c" for unit in units),
                                    "-o", exe], cwd=ROOT, check=True)
                    subprocess.run([exe], check=True, timeout=10)

    def test_effect_port_ownership_balance_and_playlist(self):
        self.check("audio", "effects/assign_port", "effects/effect_stop", "sound_preset",
                   "music/playlist", "effects/effect_status")

    def test_resource_files_ports_and_shutdown(self):
        self.check("resources", "resources", "resource_files", "resource_errors",
                   "audio_ports", "audio_close", "music/stream_open", "music/stream_close")
