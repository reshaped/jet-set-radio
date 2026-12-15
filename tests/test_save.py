from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


@unittest.skipUnless(shutil.which("cc"), "host C compiler unavailable")
class SaveTest(unittest.TestCase):
    def test_progress_reset(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "reset_progress"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/reset_progress.c",
                            "src/save/reset_progress.c", "-o", exe],
                           cwd=ROOT, check=True)
            subprocess.run([exe], check=True)

    def test_system_file_round_trip(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "save"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/save.c",
                            "src/save/storage.c", "src/save/shuffle.c", "-o", exe],
                           cwd=ROOT, check=True)
            subprocess.run([exe], check=True)

    def test_save_menu_and_vmu_program(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "save_menu"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/save_menu.c",
                            "src/save/update_save.c", "src/save/menu_state.c",
                            "src/input/controller_state.c", "-lm", "-o", exe],
                           cwd=ROOT, check=True)
            subprocess.run([exe], check=True)

    def test_graffiti_file_classification(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "graffiti_files"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/graffiti_files.c",
                            "src/graffiti/graffiti_classify.c", "src/save/save_names.c",
                            "-o", exe],
                           cwd=ROOT, check=True)
            subprocess.run([exe], check=True)

    def test_editor_letter_rotation_and_deletion(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "editor_letters"
            subprocess.run(["cc", "-std=c99", "-O2", "-fno-strict-aliasing",
                            "-Isrc", "tests/editor_letters.c", "src/editor/editor_adjust.c",
                            "src/editor/editor_keyboard.c", "-lm", "-o", exe],
                           cwd=ROOT, check=True)
            subprocess.run([exe], check=True)

    def test_editor_mask_jpeg_and_file_size_limits(self):
        sources = ("api", "encode_init", "headers", "huffman", "encode", "send",
                   "magnitude", "markers", "rgb", "ycbcr", "downsample", "fdct",
                   "quantize", "start", "export")
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "editor_encode"
            subprocess.run(["cc", "-std=c99", "-O2", "-fno-strict-aliasing",
                            "-Isrc", "tests/editor_encode.c",
                            "src/editor/editor_encode.c", "src/save/graffiti_jpeg.c",
                            "src/editor/mark_editor.c", "src/stages/stage_effects.c",
                            *(f"src/system/jpeg_{name}.c" for name in sources),
                            "src/system/jpeg.c", "-o", exe],
                           cwd=ROOT, check=True)
            subprocess.run([exe], check=True)
