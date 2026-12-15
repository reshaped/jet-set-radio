#include "enemy/fire_squad/trail.h"
#include "motion/angles.h"
#include "motion/bake.h"

#pragma opt_common_subs off
void apply_fire_squad_member_pitch(Task *task)
{
    Motion *motion, *pose;
    float frame;
    int pitch = FIRE_SQUAD_MEMBER(task)->pitch;

    if (!pitch) {
        return;
    }
    if (pitch > 0) {
        motion = MEMBER(task)->motions[FIRE_CLIP_PITCH_UP];
        if (pitch >= ANGLE_QUARTER_TURN) {
            frame = motion->frames + -1.0F;
        } else {
            frame = pitch / 16384.0F * (motion->frames + -1.0F);
        }
    } else {
        motion = MEMBER(task)->motions[FIRE_CLIP_PITCH_DOWN];
        if (pitch <= -0x2000) {
            frame = motion->frames + -1.0F;
        } else {
            frame = pitch / -8192.0F * (motion->frames + -1.0F);
        }
    }
    pose = MEMBER(task)->motion;
    bake_layers(MEMBER(task)->model, pose, 0, pose, 0, motion, frame);
}
