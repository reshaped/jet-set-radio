#include "motion/sampling.h"
#include "motion/mix.h"

MixWriter mix_writers[MOTION_FORMAT_COUNT] = {write_angle_mix, write_angle_mix,
                                              write_short_mix};

int bake_mix(Model *model, Motion *out, int frame, Motion *base,
             float base_frame, Motion *other, float other_frame, float weight)
{
    MotionState base_state, other_state;
    MotionTrack *tracks;
#ifdef NONMATCHING
    int format = motion_frame_format(out, frame);
    if (format < 0 ||
        (weight != 1 && motion_sample_format(base, base_frame) != format)) {
        return 0;
    }
    if (weight != 0) {
        if (other && other_frame == other->frames) {
            other_frame = 0;
        }
        if (motion_sample_format(other, other_frame) != format) {
            return 0;
        }
    }
#else
    int format = motion_formats[base->index];
#endif
    unsigned first, second;

    if (weight == 0) {
        weight = njFraction(base_frame);
        if (weight > 0) {
            return bake_mix(model, out, frame, base, floorf(base_frame), base,
                            ceil(base_frame), weight);
        }
        return copy_motion_frame(model, out, frame, base, floorf(base_frame));
    }
    if (weight == 1) {
        weight = njFraction(other_frame);
        if (weight > 0) {
            return bake_mix(model, out, frame, other, floorf(other_frame),
                            other, ceil(other_frame), weight);
        }
        return copy_motion_frame(model, out, frame, other, floorf(other_frame));
    }

    sample_motion(&base_state, base, base_frame);
    first = floorf(other_frame);
    second = ceil(other_frame);
    /* first wraps as second does: the calls above pass a frame's ceiling, which
     * can be other->frames itself */
    if (first >= other->frames) {
        first = 0;
    }
    if (second >= other->frames) {
        second = 0;
    }
    other_state.track = other->tracks;
    other_state.first = first;
    other_state.second = second;
    other_state.weight = njFraction(other_frame);
    tracks = out->tracks;
    mix_writers[format](model, &tracks, frame, &base_state, &other_state,
                        weight);
    return 1;
}
