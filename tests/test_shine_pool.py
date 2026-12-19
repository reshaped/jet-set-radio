"""Exercise the Dreamcast command pool against a bounded fake heap."""
from pathlib import Path
import subprocess
import tempfile
import unittest


class ShinePoolTests(unittest.TestCase):
    def test_title_task(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "shine_task_heap"
            subprocess.run([
                "cc", "-std=gnu17", "-O2", "-DDREAMCAST", "-DNONMATCHING",
                "-DSHINE_SCENERY=1", "-Isrc", "-Iengine/dc",
                "-DNINJA_ZAM_H", "-DZAM_INLINE=static inline", "-D_nj_matrix_flag_=0",
                "-isystem", "external/sh4zam/include", "-include", "sh4zam/shz_xmtrx.h",
                "-idirafter", "sdk/include",
                "tests/shine_task_heap.c", "src/task/create.c", "src/task/clear.c",
                "external/sh4zam/source/sw/shz_xmtrx_sw.c", "-lm", "-o", exe,
            ], check=True)
            subprocess.run([exe], check=True, timeout=10)

    def test_growth_and_heap_pressure(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "shine_pool"
            subprocess.run([
                "cc", "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror",
                "-DDREAMCAST", "-DNONMATCHING", "-DSHINE_SCENERY=1",
                "-Isrc", "-Iengine/dc", "tests/shine_pool.c",
                "src/task/pool.c", "src/task/pool_count.c", "-o", exe,
            ], check=True)
            subprocess.run([exe], check=True, timeout=10)

    def test_collision_pool_reuse_and_shibuya_jump(self):
        units = [
            "init", "nodes", "special", "state", "register",
            "segment", "sphere", "capsule", "group", "pairs",
            "hits", "add_hits", "segment_hits", "sphere_hits",
            "capsule_hits", "pair_hits", "segment_triangle",
        ]
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "shine_collision_heap"
            subprocess.run([
                "cc", "-std=gnu17", "-O2", "-Wall", "-Wextra", "-Werror",
                "-DDREAMCAST", "-DNONMATCHING", "-DSHINE_SCENERY=1",
                "-Isrc", "-Iengine/dc",
                "-DNINJA_ZAM_H", "-DZAM_INLINE=static inline", "-D_nj_matrix_flag_=0",
                "-isystem", "external/sh4zam/include", "-include", "sh4zam/shz_xmtrx.h",
                "-idirafter", "sdk/include",
                "tests/shine_collision_heap.c",
                *(f"src/collision/{u}.c" for u in units),
                "external/sh4zam/source/sw/shz_xmtrx_sw.c",
                "-lm", "-o", exe,
            ], check=True)
            subprocess.run([exe], check=True, timeout=10)


if __name__ == "__main__":
    unittest.main()
