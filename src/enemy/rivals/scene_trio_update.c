#include "motion/enemy_view.h"
#include "stages/stage_targets.h"
#pragma opt_common_subs off
#include "enemy/rivals/scene_trio.h"
#include "effect/effect_skate.h"
#include "motion/discrete.h"
#if defined(DREAMCAST) && defined(__sh__) && SHINE_SCENERY
_Bool scene_wall_hides_sphere(float cx, float cy, float cz, float radius);
#endif

#define OWNER(task) (TRIO(task)->enemy)
#define TARGET(task) (OWNER(task)->group_target)

/* the camera depth within which the full model draws */
#define NEAR_RANGE 100

void update_scene_trio(Task *task)
{
    if (OWNER(task)->flags & ENEMY_DEPARTED) {
        return;
    }
    if (TRIO(task)->sound) {
        if (TRIO(task)->sound->finished) {
            delete_task(&TRIO(task)->sound->task);
            TRIO(task)->sound = 0;
        } else {
            position_effect(TRIO(task)->sound, &OWNER(task)->position);
        }
    }
    if (TRIO(task)->overlay &&
        advance_motion(TRIO(task)->overlay, &TRIO(task)->overlay_frame, 1,
                       MOTION_CLAMP)) {
        TRIO(task)->overlay = 0;
    }

    check_scene_enemy_hits(task);
    scene_enemy_actions[TRIO(task)->state](task);
    animate_scene_enemy(task);
    njPushMatrixEx();
    njTranslateEx(&OWNER(task)->position);
    if (TRIO(task)->state <= TRIO_TRY_TURN) {
        rotate_z(OWNER(task)->rotation.z);
        rotate_y(OWNER(task)->rotation.y);
        rotate_x(OWNER(task)->rotation.x);
    } else {
        rotate_y(OWNER(task)->rotation.y);
        rotate_x(-OWNER(task)->rotation.x);
        rotate_z(-OWNER(task)->rotation.z);
    }
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    register_scene_enemy(task);
    if (TARGET(task)) {
        transform_target(TARGET(task));
        update_target_instance(TARGET(task), 0);
    }
    OWNER(task)->flags &= ~TRIO_SPRAYING;
    if (TRIO(task)->state == TRIO_TRY_TURN) {
        motion_points(TRIO(task)->model, TRIO(task)->pose, 0,
                      &scene_enemy_action_targets);
        aim_scene_enemy_spray(task);
        TRIO(task)->joint_position = *scene_enemy_action_targets[0].dst;
    }
    njPopMatrixEx();
}

void draw_scene_trio(Task *task)
{
    int detail;
    if (OWNER(task)->flags & ENEMY_DEPARTED) {
        return;
    }
    detail = set_enemy_detail_fade(&scene_enemy_action_bounds, NEAR_RANGE,
                                   scene_enemy_action_settings.middle_range,
                                   scene_enemy_action_settings.far_range);
    if (detail == ENEMY_CULLED) {
        OWNER(task)->flags |= TRIO_CULLED;
        return;
    }
    OWNER(task)->flags &= ~TRIO_CULLED;
    if (OWNER(task)->flags & ENEMY_HIDDEN) {
        return;
    }
#if defined(DREAMCAST) && defined(__sh__) && SHINE_SCENERY
    if (scene_wall_hides_sphere(scene_enemy_action_bounds.center.x,
                                scene_enemy_action_bounds.center.y,
                                scene_enemy_action_bounds.center.z,
                                scene_enemy_action_bounds.radius)) {
        return;
    }
#endif

    if (detail == ENEMY_FULL_DETAIL) {
        njSetTexture(TRIO(task)->textures);
        draw_motion_frame(TRIO(task)->model, TRIO(task)->pose, 0, MESH_TOON);
    } else if (detail == ENEMY_LOW_DETAIL) {
        njSetTexture(TRIO(task)->low_textures);
        draw_motion_frame(TRIO(task)->low_model, TRIO(task)->pose, 0,
                          MESH_TOON);
    } else {
        njSetTexture(TRIO(task)->low_textures);
        draw_motion_frame(TRIO(task)->low_model, TRIO(task)->pose, 0,
                          MESH_EASY);
    }
    if (draw_target_effect(TARGET(task), &TRIO(task)->target_frame)) {
        njSetTexture(OWNER(task)->target_textures);
        draw_motion(TARGET(task)->model, TRIO(task)->pose, 0, MESH_SIMPLE);
    }

#ifdef NONMATCHING
    if (!((OWNER(task)->flags & TRIO_SPRAYING) || TRIO(task)->overlay)) {
        return;
    }
#endif
    njPopMatrixEx();
    if (OWNER(task)->flags & TRIO_SPRAYING) {
        njPushMatrixEx();
        njTranslateEx(&TRIO(task)->spray_position);
        rotate_y(TRIO(task)->spray_rotation.y);
        rotate_x(-TRIO(task)->spray_rotation.x);
        rotate_z(-TRIO(task)->spray_rotation.z);
        njSetTexture(TRIO(task)->spray_textures);
        draw_motion(TRIO(task)->spray_model, TRIO(task)->spray_motion,
                    TRIO(task)->spray_frame, MESH_EASY);
        njPopMatrixEx();
    }
    if (TRIO(task)->overlay) {
        njPushMatrixEx();
        njTranslateEx(scene_enemy_action_targets[0].dst);
        draw_motion(enemy_shared_model_e, TRIO(task)->overlay,
                    TRIO(task)->overlay_frame, MESH_EASY);
        njPopMatrixEx();
    }
    njPushMatrixEx();
}
