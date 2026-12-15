#ifndef JGR_PROP_DIRECTION_H
#define JGR_PROP_DIRECTION_H

#include "timing.h"
#include "stages/view.h"
#include "runtime.h"
#include "motion/vector.h"
#include "stages/shibuya/hit_prop.h"

/* set facing to axis turned by rotation's Y angle alone */
static inline void prop_facing(Vec3 *axis, Angles *rotation, Vec3 *facing)
{
    njPushMatrix(0);
    njUnitMatrix(0);
    rotate_y(rotation->y);
    transform_vector(axis, facing);
    njPopMatrix(1);
}

/* advance *frame by step keys per thirtieth of a second. once it reaches
 * (*motion)->frames - end_offset, it stays there and *state becomes
 * TRIGGER_HOLD */
static inline void advance_prop(float *frame, Motion **motion, int *state,
                                float step, float end_offset)
{
    float last;
    *frame += step * MOTION_STEP;
    last = (*motion)->frames + -end_offset;
    if (last <= *frame) {
        *frame = last;
        *state = TRIGGER_HOLD;
    }
}

#endif
