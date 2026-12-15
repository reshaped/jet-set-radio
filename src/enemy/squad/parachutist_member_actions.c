#include "timing.h"
#pragma opt_common_subs off
#include "enemy/enemy_groups.h"
#include "enemy/squad/parachutist_member.h"
#include "enemy/enemy_sound.h"

/* a parachutist falls at 15 km/h while it drifts 10 km/h toward its target.
 * it lands at 7 km/h, which parachutist_member_decelerate brakes to 0 */
#define FALL_SPEED (1.388889F * MOTION_STEP)
#define DRIFT_SPEED (0.92592597F * MOTION_STEP)
#define LANDING_SPEED (0.64814818F * MOTION_STEP)

void parachutist_member_start(Task *task)
{
    turn_enemy_member(task);
    MEMBER(task)->next_position = MEMBER(task)->previous =
        MEMBER(task)->point.position;
    MEMBER(task)->hits = 0;
    MEMBER(task)->state = PARA_SPAWN_PART;
    MEMBER(task)->animation = PARA_ANIM_START;
    MEMBER(task)->stride_frame = MEMBER(task)->blend_frame =
        MEMBER(task)->overlay_frame = MEMBER(task)->frame = 0;
    MEMBER(task)->point.rotation.x = MEMBER(task)->point.rotation.z = 0;
}

void parachutist_member_spawn_part(Task *task)
{
    MEMBER(task)->point.flags |= ENEMY_HIDDEN;
    if (MEMBER(task)->point.flags & ENEMY_STOP_REQUEST) {
        /* @bug the &= keeps only ENEMY_DEPARTED, which a member gets only once
         * update_enemy_squad sees its squad depart. until then the member
         * ends with no flags, ENEMY_WAIT_PATH and ENEMY_HIDDEN among them,
         * and doesn't depart. every other departure sets ENEMY_DEPARTED with
         * |= */
        MEMBER(task)->point.flags &= ENEMY_DEPARTED;
    } else if (!(MEMBER(task)->point.flags & ENEMY_WAIT_PATH)) {
        MEMBER(task)->state = PARA_APPROACH;
        MEMBER(task)->animation = PARA_ANIM_START;
        MEMBER(task)->vertical_speed = -FALL_SPEED;
        MEMBER(task)->point.speed = DRIFT_SPEED;
        MEMBER(task)->point.flags &= ~ENEMY_HIDDEN;
        create_parachutist_member_part(task);
    }
}

void parachutist_member_approach(Task *task)
{
    if (!(MEMBER(task)->point.flags & ENEMY_AIRBORNE)) {
        MEMBER(task)->state = PARA_DECELERATE;
        MEMBER(task)->animation = PARA_ANIM_APPROACH;
        MEMBER(task)->point.speed = LANDING_SPEED;
    }
    MEMBER(task)->vertical_speed = -FALL_SPEED;
    move_member_towards_target(task);
    MEMBER(task)->point.flags |= MEMBER_CAN_ATTACK;
}

void parachutist_member_decelerate(Task *task)
{
    if (MEMBER(task)->frame >= MEMBER(task)->base->frames - 1) {
        MEMBER(task)->state = MEMBER_MOVE;
        MEMBER(task)->animation = MEMBER_ANIM_STRIDE;
        MEMBER(task)->point.flags &= ~MEMBER_PART_ACTIVE;
    }
    if (MEMBER(task)->point.speed > 0) {
        MEMBER(task)->point.speed -= parachutist_movement.deceleration;
        if (MEMBER(task)->point.speed < 0) {
            MEMBER(task)->point.speed = 0;
        }
    }
    move_member_towards_target(task);
}

void parachutist_member_begin_action(Task *task)
{
    MEMBER(task)->action_timer = PARACHUTIST(task)->timing->initial_ticks;
    MEMBER(task)->action_data[1] = PARACHUTIST(task)->timing->repeat_count;
    MEMBER(task)->animation = PARA_ANIM_ACTION;
    MEMBER(task)->state = PARA_TRACK_TARGET;
    MEMBER(task)->action_data[0] = ENEMY_FIRST_SHOT;
    MEMBER(task)->point.flags &= ~(ENEMY_AIM_PENDING | ENEMY_AIM_STARTED);
    if (!MEMBER(task)->sound) {
        MEMBER(task)->sound =
            play_enemy_sound(task, &MEMBER(task)->point.position, 0x7000c);
    }
    turn_enemy_member(task);
}
