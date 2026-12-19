#include "motion/enemy_view.h"
#include "enemy/enemy_resources.h"
#include "enemy/enemy_tracking.h"
#include "draw/matrix.h"
#include "motion/vector.h"
#include "enemy/squad/enemy_member.h"
#include "sound/effect_ids.h"
#include "task/pool.h"
#include "task/draw.h"
#include "motion/shadow.h"
#include "motion/discrete.h"
#include "stages/stage_targets.h"
#include "player/player.h"
#ifdef NONMATCHING
#include "midpoint.h"
#endif

#pragma opt_common_subs off

void destroy_enemy_member(Task *task)
{
    Player *player;
    CollisionBody *alternate;

    if (MEMBER(task)->grab_slot >= 0) {
        player = (Player *)find_task(TASK_PLAYER);
        if (player) {
            player->attackers[MEMBER(task)->grab_slot] = 0;
        }
    }
    syFree(MEMBER(task)->motion);
    syFree(MEMBER(task)->secondary);
    free_segment(MEMBER(task)->segment);
    if (MEMBER(task)->probe[0]) {
        free_segment(MEMBER(task)->probe[0]);
    }
    if (MEMBER(task)->probe[1]) {
        free_segment(MEMBER(task)->probe[1]);
    }
    if (MEMBER(task)->probe[2]) {
        free_segment(MEMBER(task)->probe[2]);
    }
    /* alternate may be body itself, as init_fire_squad_member sets it */
    alternate = MEMBER(task)->alternate;
    if (MEMBER(task)->body != alternate) {
        free_body(alternate);
    }
    if (MEMBER(task)->body) {
        free_body(MEMBER(task)->body);
    }
    if (MEMBER(task)->extra) {
        free_body(MEMBER(task)->extra);
    }
    if (MEMBER(task)->collision) {
        free_collision_group(MEMBER(task)->collision);
    }
    free_effect_id(task->id);
}

#define UPDATE_SOUND(slot)                                                     \
    do {                                                                       \
        if (MEMBER(task)->slot) {                                              \
            if (MEMBER(task)->slot->finished) {                                \
                delete_task(&MEMBER(task)->slot->task);                        \
                MEMBER(task)->slot = 0;                                        \
            } else {                                                           \
                position_effect(MEMBER(task)->slot,                            \
                                &MEMBER(task)->point.position);                \
            }                                                                  \
        }                                                                      \
    } while (0)

void update_enemy_member(Task *task)
{
    Task **attackers;

    if (MEMBER(task)->point.flags & ENEMY_DEPARTED) {
        return;
    }
    UPDATE_SOUND(sound);
    UPDATE_SOUND(sound_b);
    MEMBER(task)->point.distance = njDistanceP2P(
        &MEMBER(task)->point.position, &PLAYER_POSITION(MEMBER(task)->group));
    if (MEMBER(task)->point.flags & MEMBER_BRAKE_REQUEST) {
        MEMBER(task)->point.flags &= ~MEMBER_BRAKE_REQUEST;
        if (!(MEMBER(task)->point.flags & ENEMY_ATTACK_PENDING) &&
            MEMBER(task)->state != MEMBER_CHECK_GRAB) {
            MEMBER(task)->state = MEMBER_DECELERATE;
            if (MEMBER(task)->point.speed != 0) {
                MEMBER(task)->animation = MEMBER_ANIM_SLOW;
            } else {
                MEMBER(task)->animation = MEMBER_ANIM_STOP;
            }
        }
    }
    resolve_member_ground(task);
    separate_enemy_members(task);
    MEMBER(task)->actions[MEMBER(task)->state](task);
    animate_enemy_member(task);
    if (MEMBER(task)->animation != MEMBER_ANIM_HOLD_GRAB) {
        tilt_enemy_member(task);
    }
    if (MEMBER(task)->state != MEMBER_FALL) {
        MEMBER(task)->point.yaw = MEMBER(task)->point.rotation.y;
    }
    if (MEMBER(task)->grab_slot >= 0 &&
        MEMBER(task)->state != MEMBER_CHECK_GRAB) {
        attackers = MEMBER(task)->group->enemy->player->attackers;
        attackers[MEMBER(task)->grab_slot] = 0;
        MEMBER(task)->grab_slot = -1;
    }
    njPushMatrixEx();
    njTranslateEx(&MEMBER(task)->point.position);
    rotate_y(MEMBER(task)->point.yaw);
    if (MEMBER(task)->animation == MEMBER_ANIM_HOLD_GRAB ||
        MEMBER(task)->state == MEMBER_CHECK_GRAB) {
        rotate_x(-MEMBER(task)->point.rotation.x);
        rotate_z(-MEMBER(task)->point.rotation.z);
        if (MEMBER(task)->animation == MEMBER_ANIM_HOLD_GRAB) {
            transform_points(member_hold_grab_points,
                             MEMBER(task)->probe_position, 3);
        } else {
            register_member_action_segment(task);
        }
    }
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    if (MEMBER(task)->register_collision) {
        MEMBER(task)->register_collision(task);
    } else {
        register_member_collision(task);
    }
    njPopMatrixEx();
    if (!(MEMBER(task)->point.flags & ENEMY_WAIT_PATH)) {
        add_target_contact(&MEMBER(task)->point.position);
    }
}

void draw_enemy_member(Task *task)
{
    Vec3 *points;
    int mode;
    Model *model;
    EnemyMovement *movement;
    int detail;

    if (MEMBER(task)->point.flags & (ENEMY_DEPARTED | ENEMY_HIDDEN)) {
        return;
    }
    movement = MEMBER(task)->group->movement;
    detail =
        set_enemy_detail_fade(MEMBER(task)->point.bounds, movement->near_range,
                              movement->middle_range, movement->far_range);
    if (detail == ENEMY_CULLED) {
#ifdef NONMATCHING
        if (!port_is_midpoint()) {
            MEMBER(task)->point.flags |= MEMBER_CULLED;
        }
#else
        MEMBER(task)->point.flags |= MEMBER_CULLED;
#endif
        return;
    }
#ifdef NONMATCHING
    if (!port_is_midpoint()) {
        MEMBER(task)->point.flags &= ~MEMBER_CULLED;
    }
#else
    MEMBER(task)->point.flags &= ~MEMBER_CULLED;
#endif
    if (detail == ENEMY_FULL_DETAIL) {
        model = MEMBER(task)->model;
        mode = MESH_TOON;
        set_mesh_rotation(enemy_shadow_angle - MEMBER(task)->point.rotation.y);
        draw_motion(MEMBER(task)->shadow, MEMBER(task)->motion, 0,
                    MESH_ROTATED);
    } else if (detail == ENEMY_LOW_DETAIL) {
        model = MEMBER(task)->alternate_model;
        mode = MESH_TOON;
        set_mesh_rotation(enemy_shadow_angle - MEMBER(task)->point.rotation.y);
        draw_motion(MEMBER(task)->shadow, MEMBER(task)->motion, 0,
                    MESH_ROTATED);
    } else {
        model = MEMBER(task)->alternate_model;
        mode = MESH_EASY;
    }
    if (MEMBER(task)->before_draw) {
        MEMBER(task)->before_draw(task);
    }
    njSetTexture(MEMBER(task)->textures);
    if (MEMBER(task)->effect_motion) {
        motion_render_points(model, MEMBER(task)->motion, 0, mode,
                             MEMBER(task)->targets);
        njSetTexture(enemy_shared_texture);
        points = MEMBER(task)->targets[0]->dst;
        draw_directed_motion(MEMBER(task)->effect_model,
                             MEMBER(task)->effect_motion, points,
                             MEMBER(task)->effect_frame);
    } else {
        draw_motion_frame(model, MEMBER(task)->motion, 0, mode);
    }
}
