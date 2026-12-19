"""Behavior tests for callbacks using SH-4 stack arguments."""
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


class StackCalls(unittest.TestCase):
    def check(self, name, *sources):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / name
            subprocess.run(['cc', '-std=c99', '-O2', '-ffp-contract=off', '-Isrc',
                            f'tests/{name}.c', *sources, '-o', exe], check=True)
            subprocess.run([exe], check=True)

    def test_stage3_loops(self):
        self.check('stage3_loops', 'src/stages/benten/update_loop_prop.c', 'src/stages/benten/update_body_loop.c')

    def test_prop_motion(self):
        self.check('prop_motion', 'src/stages/knock_prop_update.c')
        self.check('prop_motion', '-DTEST_FLY', 'src/stages/flying_prop_update.c')

    def test_partner_transition(self):
        self.check('partner_transition', 'src/event/hold_script_partner.c',
                   'src/event/hold_script_partner_clip.c', 'src/event/loop_script_partner.c',
                   'src/event/loop_script_partner_clip.c')

    def test_script_player_steps(self):
        self.check('script_player_steps', 'src/event/script_player_steps.c')

    def test_script_model_effect(self):
        self.check('script_model_effect', 'src/event/script_model_effect.c',
                   'src/event/script_enemy_sound.c', 'src/event/script_effects.c')

    def test_stage3_prop(self):
        self.check('stage3_prop', 'src/stages/benten/prop.c')

    def test_effect_registration(self):
        self.check('effect_registration', 'src/enemy/squad/register_member_effect.c',
                   'src/enemy/register_enemy_effect_body.c')

    def test_squad_collision(self):
        self.check('squad_collision', 'src/enemy/squad/register_squad_member.c')

    def test_driver_probes(self):
        for kind, vehicle in (('patrol_car', 'PatrolCar'), ('police_bike', 'PoliceBike'),
                              ('sedan', 'Sedan')):
            with self.subTest(vehicle=vehicle):
                self.check('driver_probe', f'-DDRIVER_TYPE={vehicle}', f'-DPROBE=after_driver_{kind}',
                           f'src/enemy/vehicle/after_driver_{kind}.c')

    def test_segment_states(self):
        self.check('segment_states', 'src/enemy/squad/member_effect_arc.c',
                   'src/enemy/enemy_shared_effect_aim.c', 'src/enemy/helicopter/effect_flight.c')

    def test_segment_endpoints(self):
        self.check('segment_endpoints', 'src/player/register_player_ground_probe.c',
                   'src/enemy/squad/register_member_action_segment.c')

    def test_member_animation(self):
        self.check('member_animation', 'src/enemy/squad/animate_enemy_member.c',
                   'src/enemy/fire_squad/trail_motion.c')

    def test_award_trick(self):
        self.check('award_trick', 'src/hud/award_trick.c')

    def test_variant_transitions(self):
        self.check('variants', 'src/task/scene_load_mission_set.c', 'src/task/scene_load_attract_set.c',
                   'src/task/stage_scripts.c')

    def test_stage_transitions(self):
        self.check('stage_transitions', 'src/task/scene_load_mission.c', 'src/task/scene_load_skater.c',
                   'src/task/scene_load_attract_skater.c', 'src/task/stage_scripts.c')

    def test_emit_effects(self):
        self.check('emit_effects', 'src/effect/stage_effects.c',
                   'src/object/emit_effect_2207.c', 'src/object/emit_effect_2208.c')

    def test_stage_motion(self):
        gc = '-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections'
        self.check('stage_motion', '-ffunction-sections', gc,
                   'src/stages/benten/update_motion.c', 'src/stages/bantam/update_motion.c',
                   'src/stages/benten/motion_draw.c', 'src/stages/bantam/motion_draw.c')

    def test_spawn_models(self):
        self.check('spawn_models', *(f'src/stages/{district}/spawn_model.c'
                                     for district in ('shibuya', 'kogane', 'benten', 'bantam', 'grind_square')))

    def test_font_render(self):
        units = ('text', 'font', 'font_uv', 'font_lookup', 'draw_japanese_text',
                 'draw_latin_text', 'make_kana', 'make_kanji', 'make_ascii', 'make_latin',
                 'make_symbol')
        sources = [f'src/text/{unit}.c' for unit in units]
        self.check('font_render', *sources)
        self.check('font_render', '-DDREAMCAST', '-DNONMATCHING', '-Iengine/dc',
                   '-idirafter', 'sdk/include', *sources)

    def test_cell_light(self):
        self.check('cell_light', 'src/stages/cell_light.c')

    def test_player_motion_update(self):
        self.check('player_motion_update', 'src/player/player_motion_update.c')

    def test_player_skate_poses(self):
        self.check('player_skate_poses', 'src/player/player_slope_pose.c',
                   'src/player/player_speed_pose.c', 'src/player/player_lean_pose.c')

    def test_stagelast_animation(self):
        self.check('stagelast_animation', 'src/enemy/final/animate_set00.c',
                   'src/enemy/final/update_stagelast_alt.c', 'src/enemy/final/stagelast_cycle.c')

    def test_vehicle_animation(self):
        self.check('vehicle_animation', 'src/enemy/vehicle/update_vehicle_patrol_car.c',
                   'src/enemy/vehicle/update_vehicle_police_bike.c', 'src/enemy/vehicle/update_vehicle_sedan.c')

    def test_guard_animation(self):
        self.check('guard_animation', 'src/enemy/guard/register_guard_collision.c',
                   'src/enemy/onishima/animate_onishima.c', 'src/enemy/turban/animate_turban.c')

    def test_enemy_animation(self):
        self.check('enemy_animation', 'src/enemy/vehicle/animate_vehicle.c',
                   'src/enemy/rivals/animate_scene_enemy.c')

    def test_create_save_dialog(self):
        self.check('create_save_dialog', 'src/save/create_save_dialog.c',
                   'src/menu/option_menu.c')

    def test_reflection(self):
        self.check('reflection', 'src/draw/probe_reflection.c',
                   'src/draw/init_reflection_command.c', 'src/effect/reflection_command.c')

    def test_player_pose_transition(self):
        self.check('player_pose_transition', 'src/player/player_pose_transition.c')

    def test_reactive_prop(self):
        self.check('reactive_prop', 'src/stages/update_reactive_prop.c')

    def test_stage2_hits(self):
        self.check('stage2_hits', 'src/stages/kogane/update_bounce.c')

    def test_ground_segments(self):
        self.check('ground_segments', 'src/enemy/squad/move_enemy_squad.c', 'src/enemy/squad/move_guard.c',
                   'src/enemy/pedestrians/probe_npc_ground.c')

    def test_script_sample(self):
        self.check('script_sample', 'src/event/sample_script_player.c',
                   'src/event/sample_script_partner.c',
                   'src/event/script_partner_init.c')

    def test_stage_spawn(self):
        self.check('stage_spawn', 'src/stages/spawn_prepare.c',
                   'src/stages/spawn_update.c')

    def test_spawn_draw(self):
        self.check('spawn_draw', '-DNONMATCHING', '-idirafter', 'sdk/include',
                   'src/stages/spawn_draw.c')

    def test_prop_visibility(self):
        self.check('prop_visibility', 'src/stages/prepare_flying_prop.c',
                   'src/stages/benten/prepare_prop.c',
                   'src/stages/benten/update_breakable.c')

    def test_enemy_animation_layers(self):
        self.check('enemy_animation_layers', 'src/enemy/tank/animate_tank.c',
                   'src/enemy/squad/animate_squad_member.c',
                   'src/enemy/helicopter/update_helicopter_motion.c')

    def test_start_effect_slot(self):
        for effect in (2207, 2208, 2209):
            with self.subTest(effect=effect):
                self.check('start_effect_slot', f'-DTEST_EFFECT_ID={effect}',
                           f'src/object/start_effect_slot_{effect}.c')

    def test_prop_updates(self):
        self.check('prop_updates', 'src/stages/benten/trigger_update.c',
                   'src/stages/bantam/gate_update.c',
                   'src/stages/bantam/barrier_update.c',
                   'src/stages/bantam/swing_update.c',
                   'src/stages/grind_square/update_animated.c',
                   '-lm')

    def test_vehicle_contacts(self):
        self.check('vehicle_contacts', 'src/enemy/vehicle/register_vehicle_patrol_car.c',
                   'src/enemy/vehicle/register_rear_contacts_patrol_car.c', 'src/enemy/vehicle/register_vehicle_police_bike.c',
                   'src/enemy/vehicle/register_vehicle_sedan.c', 'src/enemy/vehicle/register_rear_contacts_sedan.c')

    def test_beam_callbacks(self):
        self.check('beam_callbacks', 'src/enemy/beam/animate_beam_task.c',
                   'src/enemy/beam/enemy_beam_track.c')

    def test_enemy_ground_probes(self):
        self.check('enemy_ground_probes', 'src/enemy/tank/check_tank_ground.c',
                   'src/enemy/squad/check_squad_ground.c',
                   'src/enemy/helicopter/probe_helicopter_ahead.c',
                   'src/enemy/helicopter/probe_helicopter_ground.c',
                   'src/enemy/helicopter/probe_helicopter_landing.c')

    def test_enemy_probes(self):
        self.check('enemy_probes', 'src/enemy/onishima/register_onishima_collision.c',
                   'src/enemy/probe_enemy_effect_ground.c')

    def test_view_probes(self):
        self.check('view_probes', 'src/camera/probe_player_view.c',
                   'src/camera/probe_view_ground.c')

    def test_beam_contacts(self):
        self.check('beam_contacts', 'src/enemy/beam/enemy_beam_fire.c',
                   'src/enemy/beam/register_beam_task.c',
                   'src/enemy/beam/update_beam_segment.c')

    def test_ambient_sound(self):
        self.check('ambient_sound', 'src/sound/effects/update_ambient_sound.c')

    def test_member_air(self):
        self.check('member_air', 'src/enemy/squad/squad_jump_start.c',
                   'src/enemy/squad/squad_jump_air.c',
                   'src/enemy/squad/bomb_member_airborne.c')

    def test_scene_enemy_props(self):
        self.check('scene_enemy_props', 'src/enemy/rivals/register_scene_enemy.c',
                   'src/object/update_contact_prop.c',
                   'src/object/update_proximity_prop.c')

    def test_ending_replay(self):
        self.check('ending_replay', 'src/event/ending_replay.c',
                   'src/object/update_scene_load.c')

    def test_player_view_update(self):
        self.check('player_view_update', 'src/camera/update_player_view.c')

    def test_prop_item(self):
        self.check('prop_item', 'src/object/update_prop_item.c')

    def test_member_target(self):
        self.check('member_target', 'src/enemy/squad/member_target.c')

    def test_advance_member_action(self):
        self.check('advance_member_action', 'src/enemy/squad/advance_member_action.c')

    def test_update_8dad4(self):
        self.check('update_blinking_prop', 'src/stages/update_blinking_prop.c')

    def test_helicopter_fire(self):
        self.check('helicopter_fire', 'src/enemy/helicopter/fire.c')

    def test_register_turban(self):
        self.check('register_turban', 'src/enemy/turban/register_turban.c')

    def test_update_scaled_bounce(self):
        self.check('update_scaled_bounce', 'src/stages/update_scaled_bounce.c')

    def test_scaled_bounce_placement(self):
        self.check('scaled_bounce', '-DNONMATCHING', '-idirafter', 'sdk/include',
                   'src/stages/scaled_bounce_draw.c', 'src/stages/update_scaled_bounce.c')

    def test_stage_placement(self):
        strip = '-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections'
        self.check('stage_placement', '-DNONMATCHING', '-idirafter', 'sdk/include',
                   '-ffunction-sections', strip, 'src/stages/shibuya/motion_draw.c',
                   'src/stages/benten/billboard.c', 'src/stages/target_draw.c')

    def test_part_attacks(self):
        self.check('part_attacks', 'src/enemy/tank/part_aim.c',
                   'src/enemy/tank/part_fire.c')

    def test_vehicle_target(self):
        self.check('vehicle_target', 'src/enemy/vehicle/vehicle_target.c')

    def test_onishima_effect(self):
        self.check('onishima_effect', 'src/enemy/onishima/fire.c')

    def test_player_points(self):
        self.check('player_points', 'src/player/update_player_points.c')

    def test_stagelast_group_update(self):
        self.check('stagelast_group_update', 'src/enemy/final/update_group_target.c')

    def test_records_draw(self):
        self.check('records_draw', 'src/menu/records_draw.c')

    def test_view_probe(self):
        self.check('view_probe', 'src/camera/view_probe.c')

    def test_score_graffiti_prompt(self):
        self.check('score_graffiti_prompt', 'src/graffiti/score_graffiti_prompt.c')

    def test_stage_target_init(self):
        self.check('stage_target_init', 'src/stages/init_stage_target.c',
                   'src/stages/init_alternate_target.c')

    def test_start_target_area(self):
        self.check('start_target_area', 'src/stages/start_target_area.c')

    def test_logo(self):
        self.check('logo', 'src/task/logo_start.c', 'src/task/logo_wait.c',
                   'src/task/logo_end.c')

    def test_player_view_effect(self):
        self.check('player_view_effect', 'src/camera/player_view_effect.c',
                   'src/task/math.c',
                   '-lm')

    def test_draw_view_command(self):
        self.check('draw_view_command', 'src/camera/draw_view_command.c')

    def test_record_scores(self):
        self.check('record_scores', 'src/menu/record_scores.c',
                   'src/menu/ranking_layout.c',
                   'src/hud/fullwidth.c',
                   'src/hud/fullwidth_numbers.c',
                   'src/menu/results_menu.c')

    def test_editor_blend(self):
        self.check('editor_blend', 'src/editor/editor_blend_update.c')

    def test_denki_contacts(self):
        self.check('denki_contacts', 'src/enemy/denki/contacts.c')

    def test_transition_updates(self):
        self.check('transition_updates', 'src/task/task_update.c',
                   'src/task/update_stage.c')

    def test_draw_health_meter(self):
        self.check('draw_health_meter', 'src/hud/draw_health_meter.c')

    def test_sound_test_code(self):
        self.check('sound_test_code', 'src/sound/test/sound_test_code.c')

    def test_draw_sound_test(self):
        self.check('draw_sound_test', 'src/sound/test/draw_sound_test.c')

    def test_prepare_transition(self):
        self.check('prepare_transition', 'src/task/prepare_transition.c',
                   'src/demos/demo_capture.c')

    def test_stage2_track_prop(self):
        self.check('stage2_track_prop', 'src/stages/kogane/update_track_prop.c')

    def test_trail_step(self):
        self.check('trail_step', 'src/enemy/final/stagelast_trail_step.c')
        self.check('trail_step', '-DTEST_MEMBER', 'src/enemy/fire_squad/trail_update.c')
        self.check('trail_step', '-DTEST_SCRIPT', 'src/event/script_trail_step.c')

    def test_trail_bodies(self):
        self.check('trail_bodies', 'src/enemy/final/register_trail_bodies.c')
        self.check('trail_bodies', '-DTEST_MEMBER', 'src/enemy/squad/register_fire_squad_member_trail.c')

    def test_editor_draw_brush(self):
        self.check('editor_draw_brush', 'src/editor/editor_draw_brush.c',
                   'src/editor/editor_brush.c', 'src/editor/mark_editor.c')

    def test_member_collision(self):
        self.check('member_collision', 'src/enemy/squad/register_member_collision.c')

    def test_player_registration(self):
        self.check('player_registration', 'src/player/player_contact.c', 'src/player/player_target.c',
                   'src/player/player_tilted_collision.c', 'src/player/player_scaled_collision.c',
                   'src/player/player_hit_parts.c', 'src/player/player_surfaces.c',
                   'src/player/register_player_ground.c', 'src/player/register_player_air.c',
                   'src/player/register_player_air_alt.c',
                   'src/player/register_player_grind.c', 'src/player/register_player_wall.c',
                   'src/player/register_player_ground_probes.c')

    def test_cell_color(self):
        sources = ('src/stages/cell_color.c', 'src/stages/cell_color_fade.c',
                   'src/stages/lights.c', 'src/stages/light_colors.c', 'src/stages/light_apply.c')
        self.check('cell_color', *sources)
        if Path('orig/1ST_READ.BIN').is_file():
            with tempfile.TemporaryDirectory() as folder:
                subprocess.run([sys.executable, 'tools/content.py', '--output', folder],
                               check=True, stdout=subprocess.DEVNULL)
                self.check('cell_color', *sources, '-DGAME_LIGHTS', '-I' + folder,
                           'src/stages/kogane/lighting.c')

    def test_tank_contacts(self):
        self.check('tank_contacts', 'src/enemy/tank/check_tank_contacts.c')

    def test_update_ribbon(self):
        self.check('update_ribbon', 'src/effect/update_ribbon.c')
        self.check('update_ribbon', 'src/effect/update_ribbon.c', '-DGAME_RIBBON_DATA',
                   'src/effect/player_effects.c')

    def test_update_skate_tracks(self):
        self.check('update_skate_tracks', 'src/effect/update_skate_tracks.c',
                   'src/effect/init_fading_track.c',
                   'src/effect/player_effects.c')
