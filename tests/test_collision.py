from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


@unittest.skipUnless(shutil.which("cc"), "host C compiler unavailable")
class CollisionTest(unittest.TestCase):
    def test_pool_geometry_and_bounds(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "collision"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/collision.c",
                            "src/collision/pairs.c", "src/collision/check_pair.c",
                            "src/collision/state.c", "src/collision/sphere.c",
                            "src/collision/tree_sphere.c", "src/collision/bounds.c",
                            "src/collision/regions.c", "src/collision/segment_bounds.c",
                            "src/collision/volume.c", "src/collision/volume_lists.c",
                            "src/collision/classify.c", "-lm", "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_dispatch_full_blocks_and_tail(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "dispatch"
            for flags in ([], ["-DNONMATCHING"]):
                with self.subTest(flags=flags):
                    subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", *flags, "tests/dispatch.c",
                                    "src/collision/dispatch.c", "src/collision/check_nodes.c",
                                    "src/collision/check_group.c", "src/collision/check_special.c",
                                    "-o", exe], check=True)
                    subprocess.run([exe], check=True)

    def test_static_and_moving_strips(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "strips"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/strips.c",
                            "src/collision/segment_strip.c", "src/collision/sphere_strip.c",
                            "src/collision/capsule_strip.c", "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_contact_projections_and_extents(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "contacts"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/contacts.c",
                            "src/collision/displacement.c", "src/collision/intersections.c",
                            "src/collision/segment_sphere.c", "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_grid_wrap_and_face_filters(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "grid"
            for flags in ([], ["-DNONMATCHING", "-idirafter", "sdk/include"]):
                with self.subTest(flags=flags):
                    subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", *flags, "tests/grid.c",
                                    "src/collision/bounds.c", "src/collision/segment_grid.c",
                                    "src/collision/sphere_grid.c", "src/collision/capsule_grid.c",
                                    "-lm", "-o", exe], check=True)
                    subprocess.run([exe], check=True, timeout=10)

    def test_registration_and_pair_hits(self):
        units = ["state", "pairs", "check_pair", "test_pair", "record_pair", "pair_hits",
                 "hits", "add_hits", "register", "segment", "sphere", "capsule", "special"]
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "bodies"
            for flags in ([], ["-DNONMATCHING", "-idirafter", "sdk/include"]):
                with self.subTest(flags=flags):
                    subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", *flags, "tests/bodies.c",
                                    *(f"src/collision/{unit}.c" for unit in units), "-lm", "-o", exe],
                                   check=True)
                    subprocess.run([exe], check=True, timeout=10)

    def test_model_geometry_and_history(self):
        units = ["group", "model", "group_update", "transform", "attachments", "moving_bounds",
                 "pairs", "body_model", "body_update", "body_transform", "corners",
                 "classify", "copy_bounds", "group_motion", "body_motion",
                 "group_keys", "body_keys", "track_formats"]
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "models"
            for flags in ([], ["-DNONMATCHING", "-idirafter", "sdk/include"]):
                with self.subTest(flags=flags):
                    subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", *flags, "tests/models.c",
                                    "src/motion/interpolate.c",
                                    *(f"src/collision/{unit}.c" for unit in units), "-lm", "-o", exe],
                                   check=True)
                    subprocess.run([exe], check=True, timeout=10)

    def test_player_impulse_direction_and_speed_limits(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "player_impulse"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/player_impulse.c",
                            "src/player/player_apply_impulse.c", "-lm", "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_player_position_delta(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "player_position_delta"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/player_position_delta.c",
                            "src/player/player_apply_position_delta.c", "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_player_reset_spawn(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "player_reset_spawn"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/player_reset_spawn.c",
                            "src/player/player_reset_spawn.c", "src/task/clear.c", "-o", exe], check=True)
            subprocess.run([exe], check=True)
