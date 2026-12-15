#include "enemy/enemy_movement.h"
#include "enemy/squad/pack.h"

#pragma opt_common_subs off

void pack_motion_select_action(Task *task)
{
    EnemyMember *v = MEMBER(task);
    if (!v->started) {
        if (!v->grab_slot) {
            v->base = v->motions[DOG_CLIP_LEAD_ACTION];
        } else {
            v->base = v->motions[DOG_CLIP_ACTION];
        }
        v->frame = 0;
        ++v->started;
    } else {
        advance_motion(v->base, &v->frame, 1, MOTION_LOOP);
    }
}

void pack_motion_action_land(Task *task)
{
    play_pack_motion(MEMBER(task), DOG_CLIP_LAND, MOTION_CLAMP);
}

void pack_motion_action_end(Task *task)
{
    play_pack_motion(MEMBER(task), DOG_CLIP_WAKE, MOTION_CLAMP);
}
