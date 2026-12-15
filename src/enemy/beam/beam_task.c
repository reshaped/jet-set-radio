#pragma opt_propagation off
#pragma opt_common_subs off
#include "motion/shadow.h"
#include "enemy/enemy_resources.h"
#include "enemy/enemy_tracking.h"
#include "draw/matrix.h"
#include "motion/enemy_view.h"
#include "enemy/beam/beam.h"
#include "sound/playback.h"
#include "stages/stage_targets.h"

#define TARGET(task) (BEAM(task)->owner->group_target)

void update_beam_task(Task *task)
{
    if (BEAM(task)->owner->flags & ENEMY_DEPARTED) {
        return;
    }
    if (BEAM(task)->sound) {
        if (BEAM(task)->sound->finished) {
            delete_task(&BEAM(task)->sound->task);
            BEAM(task)->sound = 0;
        } else {
            position_effect(BEAM(task)->sound, &BEAM(task)->owner->position);
        }
    }
    check_beam_state(task);
    enemy_beam_states[BEAM(task)->state](task);
    animate_beam_task(task);

    njPushMatrixEx();
    njTranslateEx(&BEAM(task)->owner->position);
    rotate_y(BEAM(task)->rotation.y);
    rotate_x(-BEAM(task)->owner->rotation.x);
    rotate_z(-BEAM(task)->owner->rotation.z);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    register_beam_task(task);
    if (BEAM(task)->state == SNIPER_TRACK) {
        motion_points(BEAM(task)->model, BEAM(task)->pose, 0.0F,
                      &enemy_beam_points);
        BEAM(task)->origin = enemy_beam_points->dst[0];
        update_beam_segment(task);
    }
    if (TARGET(task)) {
        transform_target(TARGET(task));
        update_target_instance(TARGET(task), 0);
    }
    njPopMatrixEx();
}

void draw_beam_task(Task *task)
{
    Vec3 *direction;
    int mode;
    Model *model;
    int detail;

    if (BEAM(task)->owner->flags & ENEMY_DEPARTED) {
        return;
    }
    detail = set_enemy_fade(&enemy_beam_bounds, enemy_beam_settings.near_range,
                            enemy_beam_settings.far_range);
    if (!detail) {
        BEAM(task)->owner->flags |= SNIPER_CULLED;
    } else {
        BEAM(task)->owner->flags &= ~SNIPER_CULLED;
    }
    if (BEAM(task)->owner->flags & ENEMY_HIDDEN) {
        return;
    }
    if (detail) {
        /* 1 is ENEMY_FULL_DETAIL */
        if (detail == 1) {
            model = BEAM(task)->model;
            mode = MESH_TOON;
            set_mesh_rotation(enemy_shadow_angle -
                              BEAM(task)->owner->rotation.y);
            draw_motion(BEAM(task)->shadow, BEAM(task)->pose, 0.0F,
                        MESH_ROTATED);
        } else {
            model = BEAM(task)->far_model;
            mode = MESH_EASY;
        }
        if (draw_target_effect(TARGET(task), &BEAM(task)->effect_frame)) {
            njSetTexture(BEAM(task)->owner->target_textures);
            draw_motion(TARGET(task)->model, BEAM(task)->pose, 0.0F,
                        MESH_SIMPLE);
        }
        njSetTexture(BEAM(task)->textures);
        if (BEAM(task)->part_motion) {
            motion_render_points(model, BEAM(task)->pose, 0.0F, mode,
                                 &enemy_beam_points);
            njSetTexture(enemy_shared_texture);
            direction = enemy_beam_points->dst;
            draw_directed_motion(BEAM(task)->part_model,
                                 BEAM(task)->part_motion, direction,
                                 BEAM(task)->part_frame);
        } else {
            draw_motion(model, BEAM(task)->pose, 0.0F, mode);
        }
    }
    if (BEAM(task)->state == SNIPER_TRACK) {
        draw_beam_segment(task);
    }
}
