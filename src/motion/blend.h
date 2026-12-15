#ifndef JGR_BLEND_H
#define JGR_BLEND_H

#include "ninja_memory.h"
#include "motion/motion.h"

/* weights 0 and 1 copy a and b. any other weight puts each component on the
 * straight line from a's to b's, truncated to an int. unlike
 * interpolate_short_angles, no component takes the short way round a turn */
static inline void blend_angles(Angles *out, Angles *a, Angles *b, float weight)
{
    if (weight == 0) {
        njMemCopy4(out, a, 3);
    } else if (weight == 1) {
        njMemCopy4(out, b, 3);
    } else {
        out->x = (b->x - a->x) * weight + a->x;
        out->y = (b->y - a->y) * weight + a->y;
        out->z = (b->z - a->z) * weight + a->z;
    }
}

#endif
