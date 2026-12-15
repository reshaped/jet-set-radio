#pragma opt_common_subs off
#include "enemy/enemy_movement.h"
#include "enemy/squad/pack.h"
#include "enemy/squad/member_transition.h"

void pack_motion_begin_action(Task *task)
{
    if (!MEMBER(task)->started) {
        if (!MEMBER(task)->grab_slot) {
            MEMBER(task)->base = MEMBER(task)->motions[DOG_CLIP_LEAD_ACTION];
        } else {
            MEMBER(task)->base = MEMBER(task)->motions[DOG_CLIP_ACTION];
        }
        MEMBER(task)->frame = 0;
        save_member_pose(MEMBER(task));
        MEMBER(task)->blend = MEMBER(task)->secondary;
        MEMBER(task)->blend_frame = 0;
        MEMBER(task)->weight = TRANSITION_WEIGHT;
        ++MEMBER(task)->started;
    } else {
        MEMBER(task)->weight -= TRANSITION_FADE;
        if (MEMBER(task)->weight <= 0) {
            MEMBER(task)->animation = DOG_ANIM_SELECT_ACTION;
        }
    }
}
