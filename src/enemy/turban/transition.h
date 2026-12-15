/* a transition mixes the pose Turban had over his new clip as blend. its
 * weight starts at TRANSITION_WEIGHT and falls by TRANSITION_FADE a tick */
#ifndef JGR_TURBAN_TRANSITION_H
#define JGR_TURBAN_TRANSITION_H

#include "system/member_offset.h"
#include "enemy/turban/turban.h"
#include "motion/mix.h"

#define TRANSITION_WEIGHT 0.8F
#define TRANSITION_FADE 0.2F

static inline void save_transition_pose(Turban *enemy)
{
    int previous = MEMBER_OFFSET(Turban, previous_pose);
    copy_motion_frame(enemy->model, *(Motion **)((char *)enemy + previous), 0,
                      enemy->pose, 0);
}

static inline void begin_transition(Turban *enemy)
{
    enemy->blend = enemy->previous_pose;
    enemy->blend_frame = 0.0F;
    enemy->weight = enemy->transition = TRANSITION_WEIGHT;
}

static inline void fade_transition(Turban *enemy)
{
    enemy->transition -= TRANSITION_FADE;
    if (enemy->transition < 0.0F) {
        enemy->transition = 0.0F;
    }
    enemy->weight = enemy->transition;
}

#endif
