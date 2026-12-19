from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest


@unittest.skipUnless(shutil.which("cc"), "host C compiler unavailable")
class TaskTest(unittest.TestCase):
    def test_peripherals(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "peripherals"
            for flags in ([], ["-DJGR_JP"]):
                with self.subTest(flags=flags):
                    subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", *flags,
                                    "tests/peripherals.c", "src/input/input.c",
                                    "src/input/controller_state.c", "-lm", "-o", exe],
                                   check=True)
                    subprocess.run([exe], check=True)

    def test_vibration_patterns(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "vibration"
            for flags in ([], ["-DNONMATCHING", "-idirafter", "sdk/include"]):
                with self.subTest(flags=flags):
                    subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", *flags,
                                    "tests/vibration.c", "-o", exe], check=True)
                    subprocess.run([exe], check=True)

    def test_lifecycle_and_frame_queues(self):
        units = ["init", "tick", "create", "update", "list", "teardown",
                 "commands", "queue", "draw", "frame", "pool", "pool_count", "math", "clear"]
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "tasks"
            linker = "-Wl,-dead_strip" if sys.platform == "darwin" else "-Wl,--gc-sections"
            for flags in ([], ["-DNONMATCHING", "-idirafter", "sdk/include"],
                          ["-DDREAMCAST", "-Iengine/dc", "engine/dc/profile.c"],
                          ["-DDREAMCAST", "-DSHINE_SCENERY=1", "-Iengine/dc",
                           "engine/dc/profile.c"]):
                with self.subTest(flags=flags):
                    subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", *flags, "-ffunction-sections",
                                    linker, "tests/tasks.c", "src/camera/player_view_commands.c",
                                    *(f"src/task/{unit}.c" for unit in units),
                                    "-lm", "-o", exe], check=True)
                    subprocess.run([exe], check=True, timeout=10)

    def test_prop_animation(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "prop_animation"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/prop_animation.c",
                            "src/stages/animated_prop_update.c", "src/stages/shibuya/motion_update.c",
                            "src/stages/shibuya/track_update.c", "src/stages/kogane/once_update.c",
                            "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_directional_props(self):
        with tempfile.TemporaryDirectory() as folder:
            for name in ("one_way_prop", "two_way_prop", "one_way_group_prop"):
                with self.subTest(prop=name):
                    exe = Path(folder) / name
                    subprocess.run(["cc", "-std=c99", "-O2", "-ffp-contract=off", "-Isrc",
                                    f'-DPROP_SOURCE="stages/{name}_update.c"',
                                    "tests/directional_prop.c", "src/stages/task_axes.c",
                                    "-o", exe], check=True)
                    subprocess.run([exe], check=True)

    def test_prop_preparation(self):
        with tempfile.TemporaryDirectory() as folder:
            cases = [(prop, []) for prop in ("light_prop", "kogane/bounce", "kogane/track_prop",
                                             "bounce_prop", "tilt_prop")]
            cases.append(("bounce_prop", ["-DNONMATCHING", "-idirafter", "sdk/include"]))
            for name, flags in cases:
                with self.subTest(prop=name, flags=flags):
                    exe = Path(folder) / Path(name).name
                    subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", *flags,
                                    f'-DPROP_SOURCE="stages/{name}_prepare.c"',
                                    "tests/prepare_bounce.c", "-o", exe], check=True)
                    subprocess.run([exe], check=True)

    def test_swing_updates(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "swing_update"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/swing_update.c",
                            "src/stages/shibuya/swing_update.c", "src/stages/swing_prop_update.c",
                            "src/stages/shibuya/gate_update.c", "src/stages/kogane/impact_update.c",
                            "-lm", "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_prop_hit(self):
        with tempfile.TemporaryDirectory() as folder:
            for name, flags in (("shibuya/turn", ["-DTEST_TURN"]), ("kogane/mirror", [])):
                with self.subTest(prop=name):
                    exe = Path(folder) / Path(name).name
                    subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", *flags,
                                    "tests/prop_hit.c", f"src/stages/{name}_update.c",
                                    "-lm", "-o", exe], check=True)
                    subprocess.run([exe], check=True)

    def test_probe_reflection(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "probe_reflection"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/probe_reflection.c",
                            "src/draw/probe_reflection.c",
                            "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_prepare_reactive_prop(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "prepare_reactive_prop"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/prepare_reactive_prop.c",
                            "src/stages/prepare_reactive_prop.c",
                            "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_pack_land(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "pack_land"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/pack_land.c",
                            "src/enemy/squad/pack_member_airborne.c",
                            "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_karate_walk(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "karate_walk"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/karate_walk.c",
                            "src/enemy/karate/walk.c",
                            "-lm",
                            "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_animate_set00(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "animate_set00"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/animate_set00.c",
                            "src/enemy/final/animate_set00.c",
                            "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_light_prop_update(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "light_prop_update"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/light_prop_update.c",
                            "src/stages/update_light_prop.c",
                            "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_tank_flight(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "tank_flight"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/tank_flight.c",
                            "src/enemy/tank/flight.c", "src/enemy/tank/impact.c",
                            "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_start_enemy_wave(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "start_enemy_wave"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/start_enemy_wave.c",
                            "src/enemy/start_enemy_wave.c", "src/object/area_wave.c",
                            "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_turban_trail(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "turban_trail"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/turban_trail.c",
                            "src/enemy/turban/trail.c", "-lm", "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_member_grab(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "member_grab"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/member_grab.c",
                            "src/enemy/squad/member_grab.c", "-lm", "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_enemy_bank_requests(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "enemy_requests"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/enemy_requests.c",
                            "src/enemy/enemy_requests.c", "src/enemy/enemy_group_update.c",
                            "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_route_npc_placement(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "npc_placement"
            linker = "-Wl,-dead_strip" if sys.platform == "darwin" else "-Wl,--gc-sections"
            subprocess.run(["cc", "-std=c99", "-O2", "-DNONMATCHING", "-Isrc",
                            "-idirafter", "sdk/include", "-ffunction-sections", linker,
                            "tests/npc_placement.c", "src/enemy/pedestrians/npc_draw.c",
                            "src/enemy/pedestrians/npc_states.c", "-o", exe], check=True)
            subprocess.run([exe], check=True, timeout=10)

    def test_route_npc_creation(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "npc_spawn"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/npc_spawn.c",
                            "src/enemy/pedestrians/npc_spawn.c", "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_garage_stage_map(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "stage_map"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/stage_map.c",
                            "src/menu/garage_menu.c", "src/menu/create_stage_map.c",
                            "src/menu/stage_map.c", "src/menu/stage_map_update.c",
                            "-lm", "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_stage_results(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "results"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/results.c",
                            "src/menu/results_update.c", "src/draw/fade.c",
                            "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_squad_route_direction(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "squad_direction"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/squad_direction.c",
                            "src/enemy/squad/squad_direction.c", "-lm", "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_stage3_signal(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "stage3_signal"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/stage3_signal.c",
                            "src/stages/benten/group3_signal.c", "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_script_sound(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "script_sound"
            kinds = ("actor", "model", "partner", "player")
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/script_sound.c",
                            "src/event/script_effects.c",
                            *(f"src/event/script_{kind}_sound.c" for kind in kinds),
                            "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_helicopter_effect(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "helicopter_effect"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/helicopter_effect.c",
                            "src/enemy/helicopter/effect_register.c", "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_player_sound_init(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "player_sound_init"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/player_sound_init.c",
                            "src/player/player_sound_init.c", "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_enemy_sound(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "enemy_sound"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/enemy_sound.c",
                            "src/enemy/enemy_sound.c", "src/event/script_enemy_sound.c",
                            "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_script_player_init(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "script_player_init"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/script_player_init.c",
                            "src/event/script_player_init.c", "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_effect_position(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "effect_position"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/effect_position.c",
                            "src/sound/effects/effect_position.c", "-lm", "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_camera_update(self):
        units = ["request", "apply", "update", "position", "parameters"]
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "camera_update"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/camera_update.c",
                            "src/motion/evaluate_camera.c",
                            *(f"src/camera/camera_{unit}.c" for unit in units),
                            "-lm", "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_effect_bank_lookup(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "lookup_effect"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/lookup_effect.c",
                            "src/sound/effects/lookup_effect.c", "src/sound/effects/effect_banks.c",
                            "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_stage_spawn_event(self):
        units = ["event_callback", "event_cleanup", "spawn_task"]
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "stage_spawn_event"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "-ffunction-sections",
                            "-Wl,-dead_strip" if sys.platform == "darwin" else "-Wl,--gc-sections", "tests/stage_spawn_event.c",
                            *(f"src/stages/{unit}.c" for unit in units), "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_target_queries(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "target_queries"
            linker = "-Wl,-dead_strip" if sys.platform == "darwin" else "-Wl,--gc-sections"
            for flags in ([], ["-DNONMATCHING", "-idirafter", "sdk/include"]):
                with self.subTest(flags=flags):
                    subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", *flags, "-ffunction-sections",
                                    linker, "tests/target_queries.c", "src/collision/volume.c",
                                    "src/stages/target_instance.c", "src/stages/target_check.c",
                                    "-lm", "-o", exe], check=True)
                    subprocess.run([exe], check=True, timeout=10)

    def test_event_target_counts(self):
        units = ["event_target_counts", "event_target_lists", "event_cleanup"]
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "event_target_counts"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/event_target_counts.c",
                            *(f"src/stages/{unit}.c" for unit in units), "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_skate_tracks(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "skate_tracks"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/skate_tracks.c",
                            "src/effect/init_fading_track.c", "src/effect/fading_track.c",
                            "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_denki_draw(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "denki_draw"
            for flags in ([], ["-DNONMATCHING", "-Iengine/dc", "-idirafter", "sdk/include"]):
                with self.subTest(flags=flags):
                    subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", *flags,
                                    "tests/denki_draw.c", "src/enemy/denki/draw.c",
                                    "-o", exe], check=True)
                    subprocess.run([exe], check=True)

    def test_helicopter_start(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "helicopter_start"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/helicopter_start.c",
                            "src/enemy/helicopter/start.c", "-o", exe], check=True)
            subprocess.run([exe], check=True)
