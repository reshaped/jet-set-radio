#include "motion/sampling.h"
#include "motion/transform.h"

int draw_depth_motion(Model *model, Motion *motion, float frame, int mode,
                      float depth)
{
    MotionState state;
#ifdef NONMATCHING
    int format = motion_sample_format(motion, frame);
    if (format < 0 || (unsigned)mode >= DEPTH_MODE_COUNT) {
        return 0;
    }
#else
    int format = motion_formats[motion->index];
#endif
    sample_motion(&state, motion, frame);
    state.mode = mode;
    depth_renderers[format](model, &state, depth);
    return 1;
}
