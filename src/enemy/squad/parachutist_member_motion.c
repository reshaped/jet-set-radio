#pragma opt_common_subs off
#include "enemy/enemy_groups.h"
#include "enemy/enemy_resources.h"
#include "motion/angles.h"
#include "enemy/squad/parachutist_member.h"

void parachutist_member_finish_action(Task *task)
{
    if (MEMBER(task)->animation == PARA_ANIM_EFFECT) {
        MEMBER(task)->animation = PARA_ANIM_RECOVER;
        MEMBER(task)->started = 0;
        if (MEMBER(task)->sound_b) {
            delete_task((Task *)MEMBER(task)->sound_b);
            MEMBER(task)->sound_b = 0;
        }
    } else if (MEMBER(task)->animation != PARA_ANIM_RECOVER) {
        MEMBER(task)->state = MEMBER_MOVE;
        MEMBER(task)->animation = MEMBER_ANIM_IDLE;
    }
}

void parachutist_member_motion_start(Task *task)
{
    if (!MEMBER(task)->started) {
        MEMBER(task)->base = MEMBER(task)->motions[25];
        MEMBER(task)->frame = 0;
        ++MEMBER(task)->started;
    } else {
        advance_motion(MEMBER(task)->base, &MEMBER(task)->frame, 1,
                       MOTION_LOOP);
    }
}

void parachutist_member_motion_approach(Task *task)
{
    if (!MEMBER(task)->started) {
        MEMBER(task)->base = MEMBER(task)->motions[26];
        MEMBER(task)->frame = 0;
        ++MEMBER(task)->started;
    } else {
        advance_motion(MEMBER(task)->base, &MEMBER(task)->frame, 1,
                       MOTION_CLAMP);
    }
}

void parachutist_member_motion_action(Task *task)
{
    if (!MEMBER(task)->started) {
        MEMBER(task)->base = MEMBER(task)->motions[27];
        MEMBER(task)->frame = 0;
        ++MEMBER(task)->started;
        MEMBER(task)->fade_weight = 0;
    } else {
        advance_motion(MEMBER(task)->base, &MEMBER(task)->frame, 1,
                       MOTION_CLAMP);
    }
}

void parachutist_member_motion_effect(Task *task)
{
    int angle;

    if (!MEMBER(task)->started) {
        MEMBER(task)->base = MEMBER(task)->motions[28];
        MEMBER(task)->frame = 0;
        ++MEMBER(task)->started;
        MEMBER(task)->effect_motion = enemy_shared_motion_b;
        MEMBER(task)->effect_frame = 0;
    } else {
        advance_motion(MEMBER(task)->base, &MEMBER(task)->frame, 1,
                       MOTION_CLAMP);
        if (MEMBER(task)->effect_motion &&
            advance_motion(MEMBER(task)->effect_motion,
                           &MEMBER(task)->effect_frame, 1, MOTION_CLAMP)) {
            MEMBER(task)->effect_motion = 0;
            if (MEMBER(task)->sound_b) {
                delete_task((Task *)MEMBER(task)->sound_b);
                MEMBER(task)->sound_b = 0;
            }
        }
        angle = signed_angle_difference(MEMBER(task)->point.rotation.y,
                                        MEMBER(task)->previous_yaw);
        if (angle == 0) {
            MEMBER(task)->overlay = 0;
            MEMBER(task)->overlay_frame = 0;
        } else if (angle > 0) {
            MEMBER(task)->overlay = MEMBER(task)->motions[34];
            advance_motion(MEMBER(task)->overlay, &MEMBER(task)->overlay_frame,
                           1, MOTION_LOOP);
        } else {
            MEMBER(task)->overlay = MEMBER(task)->motions[33];
            advance_motion(MEMBER(task)->overlay, &MEMBER(task)->overlay_frame,
                           1, MOTION_LOOP);
        }
    }
}

void parachutist_member_motion_recover(Task *task)
{
    if (!MEMBER(task)->started) {
        MEMBER(task)->base = MEMBER(task)->motions[29];
        MEMBER(task)->frame = 0;
        ++MEMBER(task)->started;
    } else if (advance_motion(MEMBER(task)->base, &MEMBER(task)->frame, 1,
                              MOTION_CLAMP)) {
        MEMBER(task)->animation = MEMBER_ANIM_IDLE;
    }
}
