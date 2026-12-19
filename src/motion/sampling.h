#ifndef JGR_MOTION_SAMPLING_H
#define JGR_MOTION_SAMPLING_H

#include "motion/motion.h"

#ifdef NONMATCHING
#include "motion/math.h"

/* the port's checks, which the original doesn't make. each returns a rotation
 * format. MOTION_NO_FORMAT means a channel mask without one, a motion without
 * tracks, or a frame outside the motion */
static inline int motion_format(unsigned index)
{
    if (index < MOTION_INDEX_COUNT) {
        int format = motion_formats[index];
        if ((unsigned)format < MOTION_FORMAT_COUNT) {
            return format;
        }
    }
    return MOTION_NO_FORMAT;
}

static inline int motion_frame_format(const Motion *motion, unsigned frame)
{
    if (!motion || !motion->tracks || frame >= motion->frames) {
        return MOTION_NO_FORMAT;
    }
    return motion_format(motion->index);
}

static inline int motion_sample_format(const Motion *motion, float frame)
{
    if (!motion || !motion->tracks || !finite_float(frame) || frame < 0 ||
        frame >= motion->frames) {
        return MOTION_NO_FORMAT;
    }
    return motion_format(motion->index);
}
#endif

/* set state to sample motion at frame from its first track. second is 0 where
 * frame rounds up past the motion's last frame. mode is left unset */
static inline void sample_motion(MotionState *state, Motion *motion,
                                 float frame)
{
#if defined(NONMATCHING) && SHINE_SCENERY
    /* Port callers have bounded frame to the clip. One truncation gives
     * both key indices and the fraction, including the last-to-first blend. */
    int first = (int)frame;
    float weight = frame - first;
    unsigned second = first + (weight != 0);
#else
    unsigned first = floorf(frame);
    unsigned second = ceil(frame);
#endif
    if (second >= motion->frames) {
        second = 0;
    }
    state->track = motion->tracks;
    state->first = first;
    state->second = second;
#if defined(NONMATCHING) && SHINE_SCENERY
    state->weight = weight;
#else
    state->weight = njFraction(frame);
#endif
}

#endif
