#include "enemy/enemy_movement.h"
#include "enemy/squad/pack.h"

#pragma opt_common_subs off

void pack_motion_stride_step(Task *task)
{
    EnemyMember *v = MEMBER(task);
    /* at step frames a tick, DOG_CLIP_STRIDE plays through in the squad's
     * movement->interval ticks. the first call takes step from base before
     * it sets base, so base must already hold a clip */
    Motion *motion = v->base;
    float step = (float)motion->frames / v->group->movement->interval;
    if (!v->started) {
        v->base = v->motions[DOG_CLIP_STRIDE];
        v->frame = 0;
        ++v->started;
    } else {
        advance_motion(motion, &v->frame, step, MOTION_CLAMP);
    }
}

void pack_motion_takeoff(Task *task)
{
    play_pack_motion(MEMBER(task), DOG_CLIP_TAKEOFF, MOTION_CLAMP);
}

void pack_motion_airborne(Task *task)
{
    play_pack_motion(MEMBER(task), DOG_CLIP_AIRBORNE, MOTION_LOOP);
}

void pack_motion_land(Task *task)
{
    play_pack_motion(MEMBER(task), DOG_CLIP_LAND, MOTION_CLAMP);
}

void pack_motion_wait(Task *task)
{
    play_pack_motion(MEMBER(task), DOG_CLIP_PACE, MOTION_LOOP);
}

void pack_motion_wake(Task *task)
{
    play_pack_motion(MEMBER(task), DOG_CLIP_WAKE, MOTION_CLAMP);
}
