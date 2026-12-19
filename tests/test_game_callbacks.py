"""Run game callbacks with a host implementation of their dependencies."""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


class GameCallbacks(unittest.TestCase):
    def check(self, name, *sources):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / name
            subprocess.run(['cc', '-std=c99', '-O2', '-Isrc',
                            f'tests/{name}.c', *sources, '-o', exe], check=True)
            subprocess.run([exe], check=True, timeout=10)

    def check_port(self, name, *sources):
        gc = '-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections'
        self.check(name, '-DNONMATCHING', '-idirafter', 'sdk/include',
                   '-ffunction-sections', '-fdata-sections', gc, *sources, '-lm')

    def test_relocate(self):
        self.check_port('relocate', 'src/archives/relocate.c', 'src/player/player_assets.c',
                        'src/player/player_lists.c', 'src/player/player_textures.c')

    def test_editor_confirmation_labels(self):
        self.check_port('editor_confirm', 'src/editor/editor_confirm_draw.c')

    def test_target_init(self):
        self.check_port('stage_target_init', 'src/stages/init_stage_target.c',
                        'src/stages/init_alternate_target.c')

    def test_pickup_draw(self):
        self.check_port('pickup_draw', 'src/task/draw.c', 'src/object/area_pickup_2207.c',
                        'src/object/item_pickup.c', 'src/graffiti/graffiti_pickup.c',
                        'src/stages/target_draw.c')

    def test_target_model(self):
        self.check_port('target_model', 'src/stages/target_create.c',
                        'src/stages/target_models.c', 'src/stages/target_paint.c')

    def test_route_guide(self):
        self.check_port('route_guide', 'src/menu/route_selection.c',
                        'src/menu/menu_selection.c', 'src/object/route_data.c',
                        'src/object/route_path.c', 'src/object/route_nearest.c')

    def test_route_visibility(self):
        self.check_port('route_visibility', '-Iengine/dc', 'src/object/route.c',
                        'src/object/route_marker_commands.c', 'src/motion/view.c')

    def test_skater_list(self):
        self.check_port('skater_list', 'src/menu/character_select.c')

    def test_script_slots(self):
        self.check_port('script_slots', 'src/event/script_actor.c',
                        'src/event/script_actor_init.c', 'src/event/script_model.c',
                        'src/event/script_model_update.c')

    def test_script_effects(self):
        self.check_port('script_model_effect', 'src/event/script_model_effect.c',
                        'src/event/script_enemy_sound.c', 'src/event/script_effects.c')

    def test_enemy_effect(self):
        self.check_port('enemy_effect')

    def test_enemy_attack_cycles(self):
        self.check_port('enemy_attack_cycles', 'src/enemy/enemy_attack_cycles.c')

    def test_enemy_banks(self):
        self.check_port('enemy_requests', 'src/enemy/enemy_requests.c',
                        'src/enemy/enemy_group_update.c', 'src/enemy/enemy_banks.c',
                        'src/enemy/enemy_controller.c')

    def test_vehicle_route(self):
        self.check_port('vehicle_route', 'src/enemy/enemy_unit.c',
                        'src/enemy/patrol_car/dispatch.c', 'src/enemy/police_bike/dispatch.c',
                        'src/enemy/sedan/dispatch.c')

    def test_midpoint_culling(self):
        self.check_port('midpoint_culling', '-Iengine/dc', 'src/enemy/onishima/update.c',
                        'src/enemy/turban/update.c', 'src/enemy/vehicle/vehicle_update.c',
                        'src/enemy/vehicle/vehicle_part.c')

    def test_enemy_routes(self):
        self.check_port('enemy_routes', 'src/enemy/guard/enemy_guard.c',
                        'src/enemy/guard/enemy_guard_speed.c', 'src/enemy/tank/part.c',
                        'src/enemy/helicopter/move.c', 'src/enemy/helicopter/stop.c')

    def test_squad_routes(self):
        self.check_port('squad_direction', 'src/enemy/squad/squad_direction.c',
                        'src/enemy/squad/squad_select.c', 'src/enemy/squad/squad_braking.c',
                        'src/enemy/tank/direction.c')

    def test_logo_pages(self):
        self.check_port('logo_pages', 'src/menu/logo_sequence.c', 'src/menu/logo_pages.c')

    def test_opening_logo(self):
        for flags in ([], ['-DJGR_JP'], ['-DJGR_EU'], ['-DJGR_EU', '-DJGR_PAL50']):
            with self.subTest(flags=flags):
                self.check_port('opening_logo', '-Iengine/dc', *flags, 'src/event/opening_logo.c')

    def test_title_input(self):
        self.check_port('title_input', 'src/menu/title.c')

    def test_subtitles(self):
        self.check_port('subtitles', 'src/event/subtitle.c')

    def test_menu_animation(self):
        self.check_port('menu_animation', 'src/save/animate.c')

    def test_placements(self):
        self.check_port('placements', 'src/stages/bantam/init.c', 'src/stages/bantam/tasks.c',
                        'src/stages/grind_square/init.c')

    def test_stage1_return_cells(self):
        self.check_port('stage1_return', '-Iengine/dc', 'src/stages/shibuya/visibility.c')

    def test_backdrop(self):
        self.check_port('backdrop', '-Iengine/dc', 'src/stages/backdrop.c')

    def test_stage_commands(self):
        self.check_port('stage_commands', 'src/stages/event_attract.c',
                        'src/stages/event_slots.c', 'src/stages/target_setup.c')

    def test_player_controls(self):
        self.check_port('player_controls', 'src/player/player_setup.c',
                        'src/player/player_input.c')

    def test_port_clock(self):
        for flags in ([], ['-DJGR_PAL50']):
            with self.subTest(flags=flags):
                self.check_port('hud_time', '-ffast-math', *flags, 'src/hud/hud_digits.c')

    def test_port_pulse_duration(self):
        self.check_port('hold_pulse', 'src/effect/pulse.c')

    def test_port_skate_tracks(self):
        self.check_port('update_skate_tracks', 'src/effect/update_skate_tracks.c',
                        'src/effect/init_fading_track.c', 'src/effect/player_effects.c')

    def test_trail_midpoint(self):
        self.check_port('trail_midpoint', '-Iengine/dc', 'src/task/trail.c',
                        'src/task/trail_queue.c', 'src/task/trail_clip.c',
                        'src/task/trail_render.c', 'src/task/trail_init.c')

    def test_save_transfer(self):
        # The VMU image routines need the SDK types without SH-4 intrinsics.
        self.check_port('save_transfer', '-DMACHINE_H', 'src/save/files.c',
                        'src/save/graffiti.c', 'src/save/image.c', 'src/save/metadata.c',
                        'src/save/transfer.c', 'src/task/clear.c', 'sdk/shinobi/vmsutil.c')

    def test_position_delta(self):
        self.check('player_position_delta', 'src/player/player_apply_position_delta.c')

    def test_write_mix(self):
        self.check('write_mix', 'src/motion/write_angle_mix.c', 'src/motion/write_short_mix.c')

    def test_stage_map_init(self):
        self.check('stage_map_init', 'src/menu/stage_map_init.c', 'src/menu/menu.c')

    def test_jpeg_decode(self):
        sources = ('bits', 'coeff', 'dequantize', 'dht', 'export', 'frame', 'idct',
                   'inverse', 'quant', 'rgb', 'scan', 'start', 'upsample', 'value')
        self.check('jpeg_decode', 'src/system/jpeg_decode.c', 'src/system/jpeg.c',
                   *(f'src/system/jpeg_{name}.c' for name in sources))

    def test_draw_pause_map(self):
        self.check('draw_pause_map', 'src/menu/draw_pause_map.c')

    def test_pause_map(self):
        self.check_port('pause_map', 'src/menu/pause_map.c')

    def test_draw_results_task(self):
        self.check('draw_results_task', 'src/menu/draw_results.c')

    def test_helicopter_trail(self):
        self.check('helicopter_trail', 'src/enemy/helicopter/draw_helicopter_trail.c')
