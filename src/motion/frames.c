#include "motion/sampling.h"

int advance_motion(Motion *motion, float *frame, float speed, int clamp)
{
#ifdef NONMATCHING
    if (!motion || !frame || !motion->frames) {
        return 0;
    }
#endif
    *frame += speed;
#ifdef NONMATCHING
    if (!finite_float(*frame)) {
        *frame = 0;
        return clamp != 0;
    }
#endif
    if (!clamp) {
        if (*frame >= motion->frames) {
            *frame -= motion->frames;
        }
        if (*frame < 0) {
            *frame += motion->frames;
        }
        if (*frame >= motion->frames) {
            *frame = 0;
        }
        if (*frame < 0) {
            *frame = motion->frames - 1;
        }
    } else {
        if (*frame > motion->frames - 1) {
            *frame = motion->frames - 1;
            return 1;
        }
        if (*frame < 0) {
            *frame = 0;
            return 1;
        }
    }
    return 0;
}

int advance_motion_range(Motion *motion, float *frame, float speed, int clamp,
                         float first, float last)
{
#ifdef NONMATCHING
    if (!motion || !frame || !motion->frames) {
        return 0;
    }
    /* the port brings first and last inside the motion. a range left empty
     * holds *frame at first */
    if (!finite_float(first) || first < 0) {
        first = 0;
    }
    if (first >= motion->frames) {
        first = motion->frames - 1;
    }
    if (!finite_float(last) || last >= motion->frames) {
        last = motion->frames - 1;
    }
    if (last <= first || !finite_float(*frame + speed)) {
        *frame = first;
        return clamp != 0;
    }
#endif
    *frame += speed;
    if (!clamp) {
#ifdef NONMATCHING
        /* the port wraps an overshoot of any length in one step, where the
         * original loops. like the loops, it leaves an overshoot of whole spans
         * on the end the frame passed */
        if (*frame < first || *frame > last) {
            float span = last - first;
            float distance = *frame < first ? first - *frame : *frame - last;
            float laps = distance / span;
            float remainder;
            if (!finite_float(laps)) {
                *frame = first;
                return 0;
            }
            remainder = distance - floorf(laps) * span;
            if (!(remainder > 0 && remainder < span)) {
                *frame = *frame < first ? first : last;
            } else {
                *frame = *frame < first ? last - remainder : first + remainder;
            }
        }
#else
        while (*frame < 0 || *frame < first) {
            *frame += last;
            *frame -= first;
        }
        while (*frame >= motion->frames || *frame > last) {
            *frame -= last;
            *frame += first;
        }
#endif
    } else {
        if (*frame > motion->frames - 1 || *frame > last) {
            *frame = last;
            return 1;
        }
        if (*frame < 0 || *frame < first) {
            *frame = first;
            return 1;
        }
    }
    return 0;
}
