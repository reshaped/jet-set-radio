#include "motion/enemy_view.h"
#include "enemy/enemy_tracking.h"
#include "draw/matrix.h"
#include "motion/vector.h"
#include "enemy/onishima/onishima.h"
#include "player/player.h"
#include "stages/stage_targets.h"
#include "motion/shadow.h"
#include "motion/discrete.h"
#ifdef NONMATCHING
#include "midpoint.h"
#endif

#pragma opt_common_subs off

#define GROUP_TARGET(e) ((e)->owner->group_target)
#define UPDATE_SOUND(e, i)                                                     \
    do {                                                                       \
        if ((e)->sounds[i]) {                                                  \
            if ((e)->sounds[i]->finished) {                                    \
                delete_task(&(e)->sounds[i]->task);                            \
                (e)->sounds[i] = 0;                                            \
            } else {                                                           \
                position_effect((e)->sounds[i], &(e)->owner->position);        \
            }                                                                  \
        }                                                                      \
    } while (0)

void update_onishima(Task *task)
{
    Onishima *e = ONISHIMA(task);
    SoundEffect *sound;

    if (e->owner->flags & ENEMY_DEPARTED) {
        return;
    }
    if (e->owner->flags & ENEMY_STOP_REQUEST) {
        e->owner->leader = 0;
        e->owner->follower = 0;
        e->state = ONISHIMA_WAIT_FOR_PATROL;
    }
    UPDATE_SOUND(e, ONISHIMA_SOUND_ACTION);
    UPDATE_SOUND(e, ONISHIMA_SOUND_MOVE);
    UPDATE_SOUND(e, ONISHIMA_SOUND_FIRE);
    if (GROUP_TARGET(e) && !(e->owner->flags & ONISHIMA_TARGET_CLEARED) &&
        GROUP_TARGET(e)->completed) {
        e->owner->flags |= ONISHIMA_INTERRUPT_PENDING | ONISHIMA_TARGET_CLEARED;
    }
    if ((e->owner->flags & ONISHIMA_INTERRUPT_PENDING) && !e->effect_motion) {
        e->state = ONISHIMA_INTERRUPT_EFFECT;
    }

    resolve_onishima_ground(task);
    onishima_states[e->state](task);
    e->owner->distance =
        njDistanceP2P(&e->owner->position, &e->owner->player->position);

    sound = e->sounds[ONISHIMA_SOUND_MOVE];
    if (!sound && e->owner->speed != 0) {
        e->sounds[ONISHIMA_SOUND_MOVE] =
            play_enemy_sound(task, &e->owner->position, ONISHIMA_SFX_MOVE);
    } else if (sound && e->owner->speed == 0) {
        delete_task(&sound->task);
        e->sounds[ONISHIMA_SOUND_MOVE] = 0;
    }
    animate_onishima(task);
    tilt_onishima(task);
    njPushMatrixEx();
    njTranslateEx(&e->owner->position);
    rotate_y(e->owner->rotation.y);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    register_onishima_collision(task);
    if (!(e->owner->flags & ENEMY_HIDDEN)) {
        if (GROUP_TARGET(e) && !GROUP_TARGET(e)->completed) {
            transform_target(GROUP_TARGET(e));
            update_target_instance(GROUP_TARGET(e), 0);
        }
        add_target_contact(&e->owner->position);
        add_enemy_point(&e->owner->position, e->owner->type);
    }
    njPopMatrixEx();
}

void draw_onishima(Task *task)
{
    Vec3 *direction;
    int detail, mode;

    if (ONISHIMA(task)->owner->flags & (ENEMY_DEPARTED | ENEMY_HIDDEN)) {
        return;
    }
    detail = set_enemy_detail_fade(
        &onishima_bounds, onishima_movement.near_range,
        onishima_movement.middle_range, onishima_movement.far_range);
    if (!detail) {
#ifdef NONMATCHING
        if (port_is_midpoint()) {
            return;
        }
#endif
        if (ONISHIMA(task)->owner->flags & ENEMY_STOP_REQUEST) {
            ONISHIMA(task)->owner->flags |= ENEMY_DEPARTED;
        }
        return;
    }
#ifdef NONMATCHING
    Model *previous = ONISHIMA(task)->model;
#endif
    if (detail == ENEMY_FULL_DETAIL) {
        ONISHIMA(task)->model = onishima_model_a;
        mode = MESH_TOON;
        set_mesh_rotation(enemy_shadow_angle -
                          ONISHIMA(task)->owner->rotation.y);
        draw_motion(ONISHIMA(task)->shadow, ONISHIMA(task)->motion, 0,
                    MESH_ROTATED);
    } else if (detail == ENEMY_LOW_DETAIL) {
        ONISHIMA(task)->model = onishima_model_c;
        mode = MESH_TOON;
        set_mesh_rotation(enemy_shadow_angle -
                          ONISHIMA(task)->owner->rotation.y);
        draw_motion(ONISHIMA(task)->shadow, ONISHIMA(task)->motion, 0,
                    MESH_ROTATED);
    } else {
        ONISHIMA(task)->model = onishima_model_c;
        mode = MESH_EASY;
    }
    if (draw_target_effect(GROUP_TARGET(ONISHIMA(task)),
                           &ONISHIMA(task)->owner->target_frame)) {
        njSetTexture(ONISHIMA(task)->owner->target_textures);
        draw_motion(GROUP_TARGET(ONISHIMA(task))->model, ONISHIMA(task)->motion,
                    0, MESH_SIMPLE);
    }
    njSetTexture(ONISHIMA(task)->textures);
    if (ONISHIMA(task)->effect_motion) {
        motion_render_points(ONISHIMA(task)->model, ONISHIMA(task)->motion, 0,
                             mode, &onishima_joint_targets);
        njSetTexture(enemy_shared_texture);
        direction = onishima_joint_targets[0].dst;
        draw_directed_motion(ONISHIMA(task)->effect_model,
                             ONISHIMA(task)->effect_motion, direction,
                             ONISHIMA(task)->effect_frame);
    } else {
        draw_motion(ONISHIMA(task)->model, ONISHIMA(task)->motion, 0, mode);
    }
#ifdef NONMATCHING
    if (port_is_midpoint()) {
        ONISHIMA(task)->model = previous;
    }
#endif
}
