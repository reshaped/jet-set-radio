#include "timing.h"
#include "stages/stage_targets.h"
#include "motion/aim.h"
#include "motion/angles.h"
#include "enemy/onishima/onishima.h"
#include "player/player.h"
#include "motion/enemy_reaction.h"

#pragma opt_common_subs off
void onishima_finish_effect(Task *task)
{
    if (!ONISHIMA(task)->owner->timer++) {
        ONISHIMA(task)->animation = ONISHIMA_ANIM_LOWER;
        ONISHIMA(task)->owner->speed = 0;
        ONISHIMA(task)->owner->target =
            &ONISHIMA(task)->owner->player->position;
        ONISHIMA(task)->effect_motion = 0;
        if (ONISHIMA(task)->sounds[ONISHIMA_SOUND_ACTION]) {
            delete_task(&ONISHIMA(task)->sounds[ONISHIMA_SOUND_ACTION]->task);
        }
        if (ONISHIMA(task)->owner->player->state == PLAYER_STATE_KNOCKDOWN) {
            ONISHIMA(task)->sounds[ONISHIMA_SOUND_ACTION] = play_enemy_sound(
                task, &ONISHIMA(task)->owner->position, ONISHIMA_SFX_KNOCKDOWN);
        } else {
            ONISHIMA(task)->sounds[ONISHIMA_SOUND_ACTION] = play_enemy_sound(
                task, &ONISHIMA(task)->owner->position, ONISHIMA_SFX_PAUSE);
        }
    } else if ((int)ONISHIMA(task)->owner->timer >= 3 * GAME_TICKS_PER_SECOND) {
        ONISHIMA(task)->owner->flags &= ~ONISHIMA_ATTACK_ACTIVE;
        ONISHIMA(task)->state = ONISHIMA_PLAN_ROUTE;
        ONISHIMA(task)->owner->flags &= ~ENEMY_ATTACK_REQUEST;
        ONISHIMA(task)->owner->timer = 0;
    }
}

void onishima_rest(Task *task)
{
    ONISHIMA(task)->animation = ONISHIMA_ANIM_SLOW;
    if (ONISHIMA(task)->owner->speed > 0) {
        ONISHIMA(task)->owner->speed -= ONISHIMA(task)->movement->deceleration;
        if (ONISHIMA(task)->owner->speed < 0) {
            ONISHIMA(task)->owner->speed = 0;
        } else {
            move_onishima_to_target(task);
            ONISHIMA(task)->owner->speed -=
                ONISHIMA(task)->movement->acceleration;
        }
    }
    check_onishima_hits(task);
    if (ONISHIMA(task)->owner->timer++ < ONISHIMA(task)->movement->wait_ticks) {
        return;
    }
    ONISHIMA(task)->owner->flags &= ~ONISHIMA_RESTING;
    ONISHIMA(task)->owner->timer = 0;
    ONISHIMA(task)->state = ONISHIMA(task)->previous_state;
}

void onishima_select_waypoint(Task *task)
{
    ONISHIMA(task)->state = ONISHIMA_TURN_TO_TARGET;
    ONISHIMA(task)->owner->speed = 0;
    ++ONISHIMA(task)->waypoint_index;
    if (ONISHIMA(task)->waypoint_index >= ONISHIMA(task)->waypoint_count) {
        ONISHIMA(task)->waypoint_index = 0;
    }
    ONISHIMA(task)->owner->target =
        &ONISHIMA(task)->points[ONISHIMA(task)->waypoint_index].position;
    ONISHIMA(task)->target_yaw = ONISHIMA(task)->owner->rotation.y;
    if (ONISHIMA(task)->target == ONISHIMA(task)->owner->group_target) {
        ONISHIMA(task)->target = 0;
    }
    face_effect_target(ONISHIMA(task)->target, &ONISHIMA(task)->target_yaw,
                       &ONISHIMA(task)->owner->position);
    if (effect_target_started(ONISHIMA(task)->target)) {
        ONISHIMA(task)->animation = ONISHIMA_ANIM_ENTER_REST;
        ONISHIMA(task)->owner->timer = 7 * GAME_TICKS_PER_SECOND;
        if (ONISHIMA(task)->sounds[ONISHIMA_SOUND_ACTION]) {
            delete_task(&ONISHIMA(task)->sounds[ONISHIMA_SOUND_ACTION]->task);
        }
        ONISHIMA(task)->sounds[ONISHIMA_SOUND_ACTION] = play_enemy_sound(
            task, &ONISHIMA(task)->owner->position, ONISHIMA_SFX_PAUSE);
    } else {
        ONISHIMA(task)->animation = ONISHIMA_ANIM_REST;
        ONISHIMA(task)->owner->timer = 2 * GAME_TICKS_PER_SECOND;
    }
    check_onishima_hits(task);
}

void onishima_turn_to_target(Task *task)
{
    ONISHIMA(task)->owner->rotation.y = step_angle(
        ONISHIMA(task)->owner->rotation.y, ONISHIMA(task)->target_yaw,
        ONISHIMA(task)->movement->angle_limit);
    if ((int)--ONISHIMA(task)->owner->timer <= 0) {
        ONISHIMA(task)->state = ONISHIMA_PLAN_ROUTE;
        ONISHIMA(task)->animation = ONISHIMA_ANIM_IDLE;
    }
    check_onishima_hits(task);
}

void onishima_wait_for_patrol(Task *task)
{
    if (ONISHIMA(task)->owner->flags & ENEMY_HIDDEN) {
        ONISHIMA(task)->owner->flags |= ENEMY_DEPARTED;
    } else if (!build_enemy_patrol_in_range(
                   ONISHIMA(task)->owner,
                   ONISHIMA(task)->movement->far_range)) {
        ONISHIMA(task)->owner->flags |= ENEMY_DEPARTED;
    } else {
        ONISHIMA(task)->owner->flags &= ~ENEMY_STOP_REQUEST;
    }
    ONISHIMA(task)->state = ONISHIMA_PATROL;
    ONISHIMA(task)->animation = ONISHIMA_ANIM_RUN;
}

#pragma opt_common_subs on
void onishima_patrol(Task *task)
{
    if (ONISHIMA(task)->owner->flags & ENEMY_DEPARTED) {
        return;
    }
    if (ONISHIMA(task)->owner->speed < ONISHIMA(task)->movement->speed * 2) {
        ONISHIMA(task)->owner->speed +=
            ONISHIMA(task)->movement->acceleration * 2;
        if (ONISHIMA(task)->owner->speed >
            ONISHIMA(task)->movement->speed * 2) {
            ONISHIMA(task)->owner->speed = ONISHIMA(task)->movement->speed * 2;
        }
    }
    if (!follow_onishima_path(task)) {
        ONISHIMA(task)->owner->flags |= ENEMY_DEPARTED;
        ONISHIMA(task)->owner->speed = 0;
    }
}

#pragma opt_common_subs off
void onishima_interrupt_effect(Task *task)
{
    ONISHIMA(task)->owner->speed = 0;
    ONISHIMA(task)->owner->target = &ONISHIMA(task)->owner->player->position;
    ONISHIMA(task)->effect_motion = 0;
    ONISHIMA(task)->owner->flags &=
        ~(ONISHIMA_INTERRUPT_PENDING | ONISHIMA_ATTACK_ACTIVE |
          ENEMY_ATTACK_REQUEST);
    ONISHIMA(task)->owner->timer = 0;
    if (ONISHIMA(task)->sounds[ONISHIMA_SOUND_ACTION]) {
        delete_task(&ONISHIMA(task)->sounds[ONISHIMA_SOUND_ACTION]->task);
    }
    ONISHIMA(task)->sounds[ONISHIMA_SOUND_ACTION] = play_enemy_sound(
        task, &ONISHIMA(task)->owner->position, ONISHIMA_SFX_PAUSE);
    ONISHIMA(task)->state = ONISHIMA_RESUME;
    ONISHIMA(task)->animation = ONISHIMA_ANIM_HOLD;
    check_onishima_hits(task);
}

void onishima_resume(Task *task)
{
    if (++ONISHIMA(task)->owner->timer > ONISHIMA(task)->movement->delay) {
        ONISHIMA(task)->state = ONISHIMA_PLAN_ROUTE;
        ONISHIMA(task)->animation = ONISHIMA_ANIM_IDLE;
    }
    check_onishima_hits(task);
}

/* the slide's speed loses this each tick. at 30 ticks a second it is the
 * next float above KMH(1) */
#define SLIDE_DECELERATION (0.0925926F * MOTION_STEP * MOTION_STEP)

#pragma opt_propagation off
static inline void slide(Onishima *e, int reverse, int animation)
{
    if (e->owner->speed != 0) {
        e->next_position.x =
            e->direction.x * e->owner->speed + e->next_position.x;
        e->next_position.y += e->owner->vertical_speed;
        e->next_position.z =
            e->direction.z * e->owner->speed + e->next_position.z;
        if (reverse) {
            int half_turn = ANGLE_HALF_TURN;
            e->owner->rotation.y = e->slide_yaw + half_turn;
        } else {
            e->owner->rotation.y = e->slide_yaw;
        }
        aim_toward_vector(&e->owner->rotation, &e->direction,
                          ONISHIMA_SLIDE_TURN);
        if (reverse) {
            e->owner->rotation.y -= ANGLE_HALF_TURN;
        }
        e->slide_yaw = e->owner->rotation.y;
        e->owner->speed -= SLIDE_DECELERATION;
        if (e->owner->speed < 0) {
            e->owner->speed = 0;
        }
    }
    if (e->animation != animation) {
        e->state =
            reverse ? ONISHIMA_RECOVER_REVERSE : ONISHIMA_RECOVER_FORWARD;
        e->animation = reverse ? ONISHIMA_ANIM_RECOVER_REVERSE
                               : ONISHIMA_ANIM_RECOVER_FORWARD;
        e->owner->speed = 0;
    }
}

static inline void recover(Onishima *e, int animation)
{
    e->next_position.y += e->owner->vertical_speed;
    if (e->animation != animation) {
        if (e->owner->flags & ONISHIMA_RESTING) {
            e->state = ONISHIMA_REST;
            e->animation = ONISHIMA_ANIM_SLOW;
        } else {
            e->state = ONISHIMA_PLAN_ROUTE;
            e->animation = ONISHIMA_ANIM_IDLE;
        }
    }
}

void onishima_slide_forward_light(Task *task)
{
    slide(ONISHIMA(task), 0, ONISHIMA_ANIM_SLIDE_FORWARD_LIGHT);
}

void onishima_slide_forward_hard(Task *task)
{
    slide(ONISHIMA(task), 0, ONISHIMA_ANIM_SLIDE_FORWARD_HARD);
}

void onishima_recover_forward(Task *task)
{
    recover(ONISHIMA(task), ONISHIMA_ANIM_RECOVER_FORWARD);
}

void onishima_slide_reverse_light(Task *task)
{
    slide(ONISHIMA(task), 1, ONISHIMA_ANIM_SLIDE_REVERSE_LIGHT);
}

void onishima_slide_reverse_hard(Task *task)
{
    slide(ONISHIMA(task), 1, ONISHIMA_ANIM_SLIDE_REVERSE_HARD);
}

void onishima_recover_reverse(Task *task)
{
    recover(ONISHIMA(task), ONISHIMA_ANIM_RECOVER_REVERSE);
}
