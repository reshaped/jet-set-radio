from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


@unittest.skipUnless(shutil.which("cc"), "host C compiler unavailable")
class SpriteTest(unittest.TestCase):
    def test_draw_player_digits(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "draw_player_digits"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/draw_player_digits.c",
                            "src/draw/draw_player_digits.c", "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_full_width_glyphs(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "full_width_glyphs"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/full_width_glyphs.c",
                            "src/text/make_kana.c", "src/text/make_kanji.c", "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_transform_and_texture_coordinates(self):
        units = ["sprites", "sprite_prepare", "sprite_quad", "sprite_transform"]
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "sprites"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/sprites.c",
                            *(f"src/draw/{unit}.c" for unit in units), "-lm", "-o", exe], check=True)
            subprocess.run([exe], check=True)
