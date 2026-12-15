from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


@unittest.skipUnless(shutil.which("cc"), "host C compiler unavailable")
class MotionTest(unittest.TestCase):
    def test_frames_joints_and_visibility(self):
        sources = ["draw", "frames", "depth_draw", "depth_mesh", "interpolate",
                   "joints", "matrices", "offset", "offset_mesh", "points",
                   "render_points", "tables", "visibility", "key_draw", "shadow_draw",
                   "key_formats", "key_tables", "linear", "spline", "pose", "camera",
                   "discrete", "frame_table", "frame_transform", "layers", "layer_transform",
                   "bake", "sample", "fade", "fade_keys", "add", "add_draw", "add_keys",
                   "add_transform", "mix", "mix_keys", "write_angle_mix", "write_short_mix",
                   "allocate", "copy_pose", "copy_frame", "copy_shorts", "copy_quaternions",
                   "expand", "expand_scales", "expand_quaternions",
                   "expand_quaternion_scales", "uv"]
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "motion"
            for flags in ([], ["-DNONMATCHING", "-Iengine/dc"]):
                with self.subTest(flags=flags):
                    subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", *flags, "tests/motion.c",
                                    "src/task/clear.c", "-idirafter", "sdk/include",
                                    "sdk/ninja/njCubicBezier.c",
                                    *(f"src/motion/{unit}.c" for unit in sources),
                                    "-lm", "-o", exe], check=True)
                    subprocess.run([exe], check=True, timeout=10)

    def test_blend_model_tree(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "blend_model_tree"
            for flags in ([], ["-DNONMATCHING", "src/motion/copy_model.c"]):
                with self.subTest(flags=flags):
                    subprocess.run(["cc", "-std=c11", "-O2", "-Isrc", "-idirafter", "sdk/include", *flags,
                                    "tests/blend_model_tree.c", "src/motion/blend_model.c",
                                    "src/motion/model_pool.c", "-o", exe], check=True)
                    subprocess.run([exe], check=True, timeout=10)
