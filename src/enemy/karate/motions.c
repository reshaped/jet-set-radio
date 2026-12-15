#include "enemy/karate/karate.h"
#include "enemy/enemy_sound.h"

#pragma opt_common_subs off
void guard_motion_choose_attack(Task *task)
{
    if (PLAYER_POSITION(GUARD(task)->member.group).y -
            GUARD(task)->member.point.position.y >
        GUARD_RAISED_ATTACK_HEIGHT) {
        GUARD(task)->member.base =
            GUARD(task)->member.motions[GUARD_CLIP_RAISED_ATTACK];
        GUARD(task)->member.animation = GUARD_ANIM_RAISED_ATTACK;
        GUARD(task)->member.action_data[0] = GUARD_EXTRA_JOINT_10;
        if (!GUARD(task)->member.sound) {
            GUARD(task)->member.sound = play_enemy_sound(
                &GUARD(task)->member.task, &GUARD(task)->member.point.position,
                GUARD_SFX_ATTACK);
        }
    } else {
        GUARD(task)->member.base =
            GUARD(task)->member.motions[GUARD_CLIP_LOW_ATTACK];
        GUARD(task)->member.animation = GUARD_ANIM_LOW_ATTACK;
        GUARD(task)->member.action_data[0] = GUARD_EXTRA_JOINT_5;
        if (!GUARD(task)->member.sound) {
            GUARD(task)->member.sound = play_enemy_sound(
                &GUARD(task)->member.task, &GUARD(task)->member.point.position,
                GUARD_SFX_LOW_ATTACK);
        }
    }
    GUARD(task)->member.frame = 0.0F;
    ++GUARD(task)->member.started;
}

static inline void advance_attack(GuardMember *g)
{
    if (advance_motion(g->member.base, &g->member.frame, 1.0F, MOTION_CLAMP)) {
        g->member.animation = MEMBER_ANIM_IDLE;
        g->member.group->enemy->flags &= ~ENEMY_ATTACK_REQUEST;
    }
    if (g->first &&
        advance_motion(g->first, &g->first_frame, 1.0F, MOTION_CLAMP)) {
        g->first = 0;
    }
}

void guard_motion_raised_attack(Task *task)
{
    advance_attack(GUARD(task));
    if (GUARD(task)->second &&
        advance_motion(GUARD(task)->second, &GUARD(task)->second_frame, 1.0F,
                       MOTION_CLAMP)) {
        GUARD(task)->second = 0;
    }
    if (GUARD(task)->member.frame == 20.0F) {
        GUARD(task)->member.model = karate_raised_model;
        GUARD(task)->member.alternate_model = karate_raised_lod_model;
        GUARD(task)->first = karate_extra_motions[0];
        GUARD(task)->first_frame = 0.0F;
    } else if (GUARD(task)->member.frame == 40.0F) {
        GUARD(task)->member.action_data[0] = GUARD_EXTRA_JOINT_13;
    } else if (GUARD(task)->member.frame == 47.0F) {
        GUARD(task)->second = karate_extra_motions[1];
        GUARD(task)->second_frame = 0.0F;
    } else if (GUARD(task)->member.frame == 63.0F) {
        GUARD(task)->member.model = karate_models[0];
        GUARD(task)->member.alternate_model = karate_lod_model;
    }
}

void guard_motion_low_attack(Task *task)
{
    advance_attack(GUARD(task));
    if (GUARD(task)->member.frame == 14.0F) {
        GUARD(task)->member.model = karate_low_model;
        GUARD(task)->member.alternate_model = karate_low_lod_model;
        GUARD(task)->first = karate_extra_motions[2];
        GUARD(task)->first_frame = 0.0F;
    } else if (GUARD(task)->member.frame == 33.0F) {
        GUARD(task)->member.model = karate_models[0];
        GUARD(task)->member.alternate_model = karate_lod_model;
    }
}
