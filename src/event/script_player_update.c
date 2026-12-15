#include "timing.h"
#include "event/script_motion.h"
#include "draw/ninja_state.h"
#include "event/script_player.h"
#include "camera/camera.h"
#include "draw/matrix.h"
#include "task/draw.h"
#include "task/pool.h"

void destroy_script_player(ScriptPlayer *player)
{
    syFree(player->pose);
    script_player = 0;
}

#pragma opt_common_subs off
#pragma opt_propagation off
void update_script_player(ScriptPlayer *player)
{
    JointMatrix joints[2];
    njPushMatrix(0);
    if (player->path) {
        sample_script_position(player->path, &player->position,
                               player->path_frame);
        sample_script_rotation(player->path, &player->rotation,
                               player->path_frame);
        sample_script_scale(player->path, &player->scale, player->path_frame);
        player->path_frame += MOTION_STEP;
        if (player->path_frame > player->path->frames + -1.0F) {
            player->path_frame = 0.0F;
            player->path = 0;
        }
    }
    if (player->sound) {
        --player->sound_ticks;
        if (player->sound_ticks < 0) {
            delete_task(&player->sound->task);
            player->sound = 0;
        } else {
            position_effect(player->sound, &player->position);
        }
    }
    player->extra_frame += MOTION_STEP;
    if (player->extra_frame >= player->extra_motion->frames + -1.0F) {
        player->accessory = ACCESSORY_LOOP;
        set_player_accessory(player, player->accessory);
        player->extra_frame = 0.0F;
    }
    script_player_steps(player, player->motion_id);
    player->frame += MOTION_STEP;
    if (player->effect_motion) {
        player->effect_frame += MOTION_STEP;
        if (player->effect_frame >= player->effect_motion->frames + -1.0F) {
            player->effect_frame = 0.0F;
        }
    }
    switch (player->state) {
    case SKATER_NEW:
        player->state = SKATER_LOOP;
        break;
    case SKATER_LOOP:
        if (player->frame >= player->motion->frames + -1.0F) {
            player->frame = 0.0F;
        }
        break;
    case SKATER_HOLD: {
        float last = player->motion->frames + -1.0F;
        if (player->frame >= last) {
            player->frame = last;
        }
        break;
    }
    case SKATER_BLEND:
        if (player->frame >= player->blend_frames) {
            player->frame = 0.0F;
            player->state = player->next_state;
        }
        break;
    }
    sample_script_player(player);
    joints[0].joint = ACCESSORY_JOINT;
    joints[0].matrix = player->accessory_matrix;
    joints[1].joint = -1;
    joints[1].matrix = 0;
    motion_matrices(player->model, player->pose, 0.0F, joints);
    njTranslateEx(&player->position);
    njRotateEx(&player->rotation, 0);
    njScaleEx(&player->scale);
    player->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(player->task.matrix));
    njPopMatrix(1);
}

void draw_script_player(ScriptPlayer *player)
{
    draw_script_player_effects(player);
    apply_camera_lighting();
    njPushMatrix(0);
    njSetTexture(player->texture);
    draw_motion(player->model, player->pose, 0.0F, MESH_TOON);
    draw_motion(player->shadow, player->pose, 0.0F, MESH_SHADOW);
    njControl3D(0);
    njMultiMatrix(0, MATRIX_ARG(player->accessory_matrix));
    njSetTexture(player->extra_texture);
    draw_motion(player->extra_model, player->extra_motion, player->extra_frame,
                MESH_TOON);
    njPopMatrix(1);
}

#pragma opt_common_subs reset
#pragma opt_propagation reset

DEFINE_ALTERNATE_CLIP_TEST(player_clip_is_alternate, ScriptPlayer)

void select_player_motion(ScriptPlayer *player, int id)
{
    player->previous = player->motion;
    if (player->state == SKATER_BLEND) {
        player->previous_frame = 0.0F;
    } else {
        player->previous_frame = player->frame;
    }
    player->motion_id = id;
    current_player_motion(id, &player->motion);
}

void select_player_clip(ScriptPlayer *player, Motion *motion)
{
    player->previous = player->motion;
    player->previous_frame = player->frame;
    player->motion = motion;
}
