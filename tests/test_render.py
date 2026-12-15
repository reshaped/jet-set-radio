from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


@unittest.skipUnless(shutil.which("cc"), "host C compiler unavailable")
class RenderTest(unittest.TestCase):
    def test_create_texture_buffers(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "create_texture_buffers"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/create_texture_buffers.c",
                            "src/draw/create_texture_buffers.c", "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_offscreen_pass_and_texture_buffers(self):
        units = ["render", "submit", "texture_buffer", "texture_draw"]
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "render"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/render.c",
                            *(f"src/draw/{unit}.c" for unit in units), "-lm", "-o", exe], check=True)
            subprocess.run([exe], check=True)
