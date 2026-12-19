#include "player/player.h"
#include "motion/angles.h"
#include "player/player_hits.h"
#include "player/player_pose.h"
#include "task/demo_capture.h"
#include "player/player_input.h"
#include "player/player_assets.h"
#include "collision/body_model.h"
#include "stages/stage_targets.h"
#include "camera/view_commands.h"
#include "task/draw.h"
#include "task/scene.h"
#if defined(DREAMCAST) && SHINE_SCENERY
#include <dc/render.h>
#endif

#pragma opt_common_subs off
void init_player(Task *task, void *arg)
{
    Player *player = (Player *)task;
    PlayerSpawn *spawn;
    int character, i;
    PlayerSetup *setup = (PlayerSetup *)arg;

    spawn = setup->spawn;
    player_set_spawn_position(player, spawn);
    player->prompt_task = setup->prompt_task;
    player->last_point_task = setup->last_point_task;

    /* a SKATER_STAND_IN spawn borrows another skater's assets. attract
     * playback takes the skater the scene has selected, and anything else
     * takes Beat. Player.character stays SKATER_STAND_IN, whose entry of
     * skater_settings holds Beat's stats whichever assets it borrows */
    character = spawn->character;
    if (character == SKATER_STAND_IN) {
        if (attract_playback) {
            Scene *scene = (Scene *)find_task(TASK_SCENE);
#ifdef NONMATCHING
            character = scene ? scene->selection.character : SKATER_BEAT;
#else
            character = scene->selection.character;
#endif
        } else {
            character = SKATER_BEAT;
        }
    }
    player->character = spawn->character;
    player->flags = setup->flags;
    player->voice_bank = setup->voice_bank;
    player->effect_bank = setup->effect_bank;
    player->model_variant = setup->model_variant;

    if (player->flags & PLAYER_SECONDARY) {
        player->model = player->model_sets[0] =
            player_model_0_variant(character, player->model_variant);
        player->model_sets[1] =
            player_model_2_variant(character, player->model_variant);
        player->far_model = player->far_model_sets[0] =
            player_model_1_variant(character, player->model_variant);
        player->far_model_sets[1] =
            player_model_3_variant(character, player->model_variant);
        player->textures = player->texture_sets[0] =
            player_texture_0_variant(character, player->model_variant);
        player->texture_sets[1] =
            player_texture_2_variant(character, player->model_variant);
        player->far_textures = player->far_texture_sets[0] =
            player_texture_1_variant(character, player->model_variant);
        player->far_texture_sets[1] =
            player_texture_3_variant(character, player->model_variant);
        player->aux_model =
            player_model_5_variant(character, player->model_variant);
        player->aux_textures =
            player_texture_5_variant(character, player->model_variant);
    } else {
        player->model = player->model_sets[0] = player_model_0(character);
        player->model_sets[1] = player_model_2(character);
#if defined(DREAMCAST) && SHINE_SCENERY
        skater_bodies_prepare(player->model_sets[0], player->model_sets[1]);
#endif
        player->far_model = player->far_model_sets[0] =
            player_model_1(character);
        player->far_model_sets[1] = player_model_3(character);
        player->textures = player->texture_sets[0] =
            player_texture_0(character);
        player->texture_sets[1] = player_texture_2(character);
        player->far_textures = player->far_texture_sets[0] =
            player_texture_1(character);
        player->far_texture_sets[1] = player_texture_3(character);
        player->aux_model = player_model_5(character);
        player->aux_textures = player_texture_5(character);
    }

    player->grinds = player_grind_list(character);
    player->alternate_grinds = player_alt_grind_list(character);
    player->air = player_air_list(character);
    player->alternate_air = player_alt_air_list(character);
    player->collision_model = player->collision_sets[0] =
        player_collision_tree(character);
    player->collision_sets[1] = player_extra_collision_tree(character);
    player->motion_table = player_motions(character);
    player->aux_motions = player_extra_motions(character);
    if (player->flags & PLAYER_LOAD_OVERLAY) {
        if (player->flags & PLAYER_SECONDARY) {
            player->overlay_model =
                player_model_4_variant(character, player->model_variant);
        } else {
            player->overlay_model = player_model_4(character);
        }
    } else {
        player->overlay_model = 0;
    }

    if (player->flags & PLAYER_HAS_TARGET) {
        njPushMatrixEx();
        njTranslateEx(&player->position);
        rotate_x(player->body_angles.x);
        rotate_z(player->body_angles.z);
        rotate_y(player->body_angles.y + ANGLE_HALF_TURN);
        player->stage_target =
            create_standard_target(player_target_object(character));
        njPopMatrixEx();
        player->stage_target_textures = *capture_slots[0];
    } else {
        player->stage_target = 0;
    }

    player->trigger = setup->events;
    player->trigger_result = setup->event_list;
    player->settings = &player_settings;
    player->stats = skater_settings[player->character];
    player->alternate_tricks = 0;
    player->right_trigger_held = 0;

    player->sweep_probe = create_segment(task->id);
    player->extension_probe = create_segment(task->id);
    player->edge_probe = create_segment(task->id);
    player->water_probe = create_segment(task->id);
    player->capsules[0] = create_capsule(task->id);
    player->capsules[1] = create_capsule(task->id);
    player->capsules[2] = create_capsule(task->id);
    player->body = create_body(1, 0x7ef, 0, player->collision_model);
    player->collision_group = create_collision_group(&player_collision_model);
    for (i = 0; i < 3L; ++i) {
        player->ground_probes[i] = create_segment(task->id);
    }
    for (i = 0; i < 3L; ++i) {
        player->offset_probes[i] = create_segment(task->id);
    }

    allocate_player_poses(player);
    player->blend_step = 1;
    clear_player_stick_history(player);
    player->lean = 0;
    player->just_spawned = 1;
    if (player->flags & PLAYER_WAIT_FOR_INTRO) {
        player->update = player_wait_for_resume;
    } else {
        player_resume(player, RESUME_FINISH_IDLE);
    }
    update_player_points(player);
    if (player->flags & PLAYER_CREATE_VIEW) {
        if (player->flags & PLAYER_ACTIVE_VIEW) {
            player->view = create_player_view(player, 1);
        } else {
            player->view = create_player_view(player, 0);
        }
    } else {
        player->view = (PlayerView *)find_task(TASK_CAMERA);
    }

    update_player_motion(player);
    create_player_effects(task, character);
    player->grind_stance = 0;
    player->grind_stop_timer = 0;
    player->grind_ended = 0;
    player->stage_progress = 0;
    player->max_health = player->stats->max_health;
    player->health = player->max_health;
    player->defeated = 0;
    player->graffiti_type = player->stats->graffiti_type;
    player->spray_capacity = player->stats->spray_capacity;
    if (player->character == SKATER_STAND_IN ||
        (player->flags & PLAYER_START_FULL)) {
        player->spray_count = player->spray_capacity;
    } else {
        player->spray_count = 0;
    }

    player->contact = 0;
    player->hit_timer = 0;
    player->secondary_timer = 0;
    player->grind_loop_sound = 0;
    player->spray_loop_sound = 0;
    player->spawn_ticks = 0;
    player->finish_motion_done = 0;
    reset_player_combo(player);
    player->random_seed = 1;
    reset_player_combo(player);
    player->event_distance = 0;
    player->event_time = 0;
    player->event_angle = 0;
    if (player->flags & PLAYER_SECONDARY) {
        setup_task_work(task, WORK_REPEAT, 0);
    } else {
        setup_task_work(task, 0x100, 0);
    }
}
