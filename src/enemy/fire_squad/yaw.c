#include "motion/angles.h"
#include "enemy/fire_squad/fire_squad.h"
#include "system/member_offset.h"
#include "motion/bake.h"

#pragma opt_common_subs off
#pragma opt_propagation off
/* yaw turns at most this far a tick, 10 degrees */
#define YAW_STEP 0x71c

void apply_fire_squad_member_yaw(Task *task)
{
    Motion *motion, *pose;
    float frame;
    int yaw;
    unsigned offset = MEMBER_OFFSET(FireSquadMember, yaw);

    FIRE_SQUAD_MEMBER(task)->yaw =
        step_angle(*(int *)((char *)task + offset),
                   FIRE_SQUAD_MEMBER(task)->target_yaw, YAW_STEP);
    yaw = FIRE_SQUAD_MEMBER(task)->yaw;
    if (!yaw) {
        return;
    }
    if (yaw > 0) {
        motion = MEMBER(task)->motions[FIRE_CLIP_YAW_POSITIVE];
        if (yaw >= ANGLE_QUARTER_TURN) {
            frame = motion->frames + -1.0F;
        } else {
            frame = yaw / 16384.0F * (motion->frames + -1.0F);
        }
    } else {
        motion = MEMBER(task)->motions[FIRE_CLIP_YAW_NEGATIVE];
        if (yaw <= -ANGLE_QUARTER_TURN) {
            frame = motion->frames + -1.0F;
        } else {
            frame = yaw / -16384.0F * (motion->frames + -1.0F);
        }
    }
    pose = MEMBER(task)->motion;
    bake_layers(MEMBER(task)->model, pose, 0, pose, 0, motion, frame);
}
