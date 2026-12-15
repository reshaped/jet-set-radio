#include "enemy/enemy_groups.h"
#include "enemy/fire_squad/trail.h"

#pragma opt_common_subs off
void fire_squad_member_motion_windup(Task *task)
{
    if (!MEMBER(task)->started) {
        MEMBER(task)->overlay_frame = 0;
        ++MEMBER(task)->started;
        MEMBER(task)->fade_weight = 0;
        MEMBER(task)->base = MEMBER(task)->motions[FIRE_CLIP_WINDUP];
    } else if (advance_motion(MEMBER(task)->base, &MEMBER(task)->frame, 1,
                              MOTION_CLAMP)) {
        MEMBER(task)->animation = FIRE_ANIM_TRAIL;
    }
}
