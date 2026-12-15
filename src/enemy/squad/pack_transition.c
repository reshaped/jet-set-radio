#include "timing.h"
#pragma opt_common_subs off
#include "enemy/enemy_movement.h"
#include "enemy/squad/pack.h"
#include "enemy/squad/member_transition.h"

void pack_motion_idle(Task *task)
{
    if (!MEMBER(task)->started) {
        save_member_pose(MEMBER(task));
        MEMBER(task)->base = MEMBER(task)->motions[DOG_CLIP_IDLE];
        MEMBER(task)->frame = 0;
        begin_member_transition(MEMBER(task));
        ++MEMBER(task)->started;
        return;
    }
    if (MEMBER(task)->fade_weight <= 0.0F) {
        MEMBER(task)->blend = 0;
        advance_motion(MEMBER(task)->base, &MEMBER(task)->frame, 1,
                       MOTION_LOOP);
    } else {
        fade_member_transition(MEMBER(task));
    }
    if ((MEMBER(task)->point.position.x - MEMBER(task)->previous.x) *
                (MEMBER(task)->point.position.z - MEMBER(task)->previous.z) !=
            0 ||
        MEMBER(task)->saved_yaw != MEMBER(task)->point.rotation.y) {
        MEMBER(task)->animation = DOG_ANIM_MOVE;
    }
}

void pack_motion_move(Task *task)
{
    float speed;

    if (!MEMBER(task)->started) {
        save_member_pose(MEMBER(task));
        MEMBER(task)->base = MEMBER(task)->motions[DOG_CLIP_PACE];
        advance_motion(MEMBER(task)->base, &MEMBER(task)->stride_frame, 1,
                       MOTION_LOOP);
        begin_member_transition(MEMBER(task));
        MEMBER(task)->stride_weight = 0;
        ++MEMBER(task)->started;
        return;
    }
    speed = MEMBER(task)->point.speed;
    if (speed == 0 &&
        MEMBER(task)->saved_yaw == MEMBER(task)->point.rotation.y) {
        MEMBER(task)->animation = MEMBER_ANIM_IDLE;
        return;
    }
    if (MEMBER(task)->fade_weight > 0.0F) {
        fade_member_transition(MEMBER(task));
        MEMBER(task)->stride_weight = 0;
        advance_motion(MEMBER(task)->base, &MEMBER(task)->frame, 1,
                       MOTION_LOOP);
    } else if (speed <= PACE_CLIP_MAX_SPEED) {
        MEMBER(task)->base = MEMBER(task)->motions[DOG_CLIP_PACE];
        advance_motion(MEMBER(task)->base, &MEMBER(task)->frame, 1,
                       MOTION_LOOP);
    } else {
        MEMBER(task)->base = MEMBER(task)->motions[DOG_CLIP_RUN];
        advance_motion(MEMBER(task)->base, &MEMBER(task)->frame, 1,
                       MOTION_LOOP);
    }
}
