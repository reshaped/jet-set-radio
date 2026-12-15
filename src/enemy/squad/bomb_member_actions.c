#include "enemy/squad/bomb_member.h"
#include "effect/pulse.h"

/* MEMBER_CLOSE_TO_PLAYER is set inside CLOSE_RANGE and kept until
 * CLOSE_RANGE_EXIT, in decimetres */
#define CLOSE_RANGE 20.0F
#define CLOSE_RANGE_EXIT 25.0F

#pragma opt_common_subs off
#pragma opt_propagation off
static inline Task *add_member_pulse(Task *task, int frames)
{
    int collides = 1;
    return create_pulse(task, &MEMBER(task)->point.position, frames, collides,
                        1.0F);
}

void bomb_member_wait(Task *task)
{
    if (MEMBER(task)->point.flags & ENEMY_STOP_REQUEST) {
        MEMBER(task)->state = BOMB_APPROACH;
        MEMBER(task)->animation = MEMBER_ANIM_STRIDE;
    } else if (!(MEMBER(task)->point.flags & ENEMY_WAIT_PATH)) {
        MEMBER(task)->state = MEMBER_WAKE;
        MEMBER(task)->animation = MEMBER_ANIM_WAKE;
    } else {
        handle_member_player_hits(task);
    }
    if (MEMBER(task)->group->enemy->type == ENEMY_BOMBER_ALT &&
        !(MEMBER(task)->point.flags & ENEMY_HIDDEN) &&
        !BOMB_MEMBER(task)->pulses[0]) {
        /* -1 holds each pulse until the member's task is deleted */
        int frames = -1;
        BOMB_MEMBER(task)->pulses[0] = add_member_pulse(task, frames);
        BOMB_MEMBER(task)->pulses[1] = add_member_pulse(task, -1);
    }
}

void bomb_member_approach(Task *task)
{
    move_member_towards_target(task);
    if (MEMBER(task)->point.flags & ENEMY_ATTACK_REQUEST) {
        MEMBER(task)->state = MEMBER_JUMP;
        MEMBER(task)->point.flags &= ~MEMBER_CLOSE_TO_PLAYER;
    } else if (MEMBER(task)->point.flags & ENEMY_TARGET_COMPLETE) {
        MEMBER(task)->state = BOMB_RECOVER;
        MEMBER(task)->animation = BOMB_ANIM_LOOP;
        MEMBER(task)->point.flags &= ~MEMBER_CLOSE_TO_PLAYER;
        MEMBER(task)->point.speed = 0;
    } else {
        handle_member_player_hits(task);
        if (MEMBER(task)->point.distance < CLOSE_RANGE) {
            MEMBER(task)->point.flags |= MEMBER_CLOSE_TO_PLAYER;
        } else {
            unsigned mask = MEMBER_CLOSE_TO_PLAYER;
            if ((MEMBER(task)->point.flags & mask) &&
                MEMBER(task)->point.distance < CLOSE_RANGE_EXIT) {
                MEMBER(task)->point.flags |= MEMBER_CLOSE_TO_PLAYER;
            } else {
                MEMBER(task)->point.flags &= ~MEMBER_CLOSE_TO_PLAYER;
            }
        }
    }
}
