#include "motion/sampling.h"
#include "motion/add.h"

FrameWriter additive_writers[MOTION_FORMAT_COUNT] = {
    write_angle_additive, write_angle_additive, write_short_additive};

int bake_additive(Model *model, Motion *out, int frame, Motion *base,
                  float base_frame, Motion *overlay, float overlay_frame)
{
    MotionState a, b;
    MotionTrack *tracks;
#ifdef NONMATCHING
    int format = motion_sample_format(base, base_frame);
    if (format < 0 || motion_frame_format(out, frame) != format ||
        motion_sample_format(overlay, overlay_frame) < 0) {
        return 0;
    }
#else
    int format = motion_formats[base->index];
#endif
    sample_motion(&a, base, base_frame);
    sample_motion(&b, overlay, overlay_frame);
    tracks = out->tracks;
    additive_writers[format](model, &tracks, frame, &a, &b);
    return 1;
}

#define WRITE_ANGLES write_angle_additive
#define WRITE_SHORTS write_short_additive
#define WRITE_POSITION add_position
#define WRITE_ROTATION add_rotation
#define WRITE_SCALE add_scale
#define WRITE_SHORT_ROTATION add_short_rotation
#include "motion/write_frames.h"
