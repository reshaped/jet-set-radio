#ifndef JGR_MEMBER_TRANSITION_H
#define JGR_MEMBER_TRANSITION_H

#include "enemy/squad/enemy_member.h"
#include "system/member_offset.h"
#include "motion/mix.h"

/* a transition blends the pose saved in member->secondary into the new clip.
 * its weight starts at TRANSITION_WEIGHT and falls by TRANSITION_FADE a
 * tick */
#define TRANSITION_WEIGHT 0.8F
#define TRANSITION_FADE 0.2F

static inline void save_member_pose(EnemyMember *member)
{
    /* copy the pose in member->motion into member->secondary. the call
     * reads secondary through its byte offset */
    int offset = MEMBER_OFFSET(EnemyMember, secondary);
    copy_motion_frame(member->model, *(Motion **)((char *)member + offset), 0,
                      member->motion, 0);
}

static inline void begin_member_transition(EnemyMember *member)
{
    member->blend = member->secondary;
    member->blend_frame = 0;
    member->weight = member->fade_weight = TRANSITION_WEIGHT;
}

static inline void fade_member_transition(EnemyMember *member)
{
    member->fade_weight -= TRANSITION_FADE;
    if (member->fade_weight < 0) {
        member->fade_weight = 0;
    }
    member->weight = member->fade_weight;
}

#endif
