from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

GC_SECTIONS = "-Wl,-dead_strip" if sys.platform == "darwin" else "-Wl,--gc-sections"
LOADER = ["tests/loader.c", "src/task/transition.c", "src/task/process_transition.c",
          "src/task/transition_slots.c", "src/draw/texture_buffer.c",
          "src/sound/music/stream_guard.c", "src/sound/music/stream_state.c",
          "src/sound/sound_transfer.c", "src/sound/effects/effect_slot.c"]


@unittest.skipUnless(shutil.which("cc"), "host C compiler unavailable")
class TransitionTest(unittest.TestCase):
    def test_script_scheduling_and_texture_cleanup(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "transition"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/transition.c",
                            "src/task/transition.c", "src/task/transition_slots.c",
                            "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def check_archives(self, name, *sources):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / name
            for flags in ([], ["-DJGR_JP"], ["-DJGR_EU"], ["-DJGR_EU", "-DJGR_PAL50"]):
                with self.subTest(flags=flags):
                    subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "-ffunction-sections",
                                    GC_SECTIONS, *flags, f"tests/{name}.c", *sources,
                                    "src/archives/names.c", "src/archives/partitions.c",
                                    "-o", exe], check=True)
                    subprocess.run([exe], check=True)

    def test_archive_partitions(self):
        self.check_archives("archive_partitions", "src/archives/load.c")

    def test_member_retries(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "loader"
            for flags in ([], ["-DDREAMCAST", "-DNINJA_ZAM_H", "-DZAM_INLINE=static inline",
                               "-D_nj_matrix_flag_=0", "-isystem", "external/sh4zam/include",
                               "-include", "sh4zam/shz_xmtrx.h"]):
                with self.subTest(flags=flags):
                    subprocess.run(["cc", "-std=gnu17", "-O2", "-Isrc", "-Iengine/dc",
                                    "-idirafter", "sdk/include", "-ffunction-sections",
                                    GC_SECTIONS, "-DNONMATCHING", *flags, *LOADER,
                                    "src/archives/names.c", "src/archives/partitions.c",
                                    "-o", exe], check=True)
                    subprocess.run([exe], check=True)

    def test_archive_requests(self):
        tables = ["requests", "enemy", "stage1_area", "stage2_area", "stage3_zone",
                  "letter_textures", "dispatch"]
        self.check_archives("archive_requests",
                            *(Path("src/archives", name + ".c") for name in tables),
                            "src/event/attract.c", "src/text/font_textures.c",
                            *sorted(Path("src/textures").rglob("*.c")),
                            *sorted(Path("src/demos").glob("demo_[0-9]*.c")),
                            *(f"src/stages/{d}/textures.c" for d in ("shibuya", "kogane", "benten")),
                            *LOADER)
