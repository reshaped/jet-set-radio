#include "motion/sampling.h"
#include "ninja_memory.h"
#include "motion/mix.h"

typedef void (*FrameCopy)(Model *, MotionTrack **, int, MotionTrack **, int);
FrameCopy frame_copies[MOTION_FORMAT_COUNT] = {copy_angles, copy_quaternions,
                                               copy_short_angles};

/* each out track's channel bits become its src track's. a channel src lacks
 * is then gone from every frame of out, not just from frame */
int copy_motion_frame(Model *model, Motion *out, int frame, Motion *src,
                      unsigned index)
{
    MotionTrack *dest, *source;
    int format, other;
#ifdef NONMATCHING
    format = motion_frame_format(out, frame);
    if (format < 0) {
        return 0;
    }
    other = motion_frame_format(src, index);
#else
    if (out->index >= MOTION_INDEX_LIMIT) {
        return 0;
    }
    format = motion_formats[out->index];
    if (src->index >= MOTION_INDEX_LIMIT) {
        return 0;
    }
    other = motion_formats[src->index];
#endif
    if (format != other) {
        return 0;
    }
    dest = out->tracks;
    source = src->tracks;
    frame_copies[format](model, &dest, frame, &source, index);
    return 1;
}

void copy_angles(Model *model, MotionTrack **out, int frame, MotionTrack **src,
                 int index)
{
    while (model) {
        MotionTrack *dest = *out;
        MotionTrack *source = *src;
        if (source->channels & CHANNEL_POSITION) {
            Vec3 *new_position = vec_at(dest->positions, frame);
            Vec3 *position = vec_at(source->positions, index);
            dest->channels |= CHANNEL_POSITION;
            *new_position = *position;
        } else {
            dest->channels &= ~CHANNEL_POSITION;
        }
        if (source->channels & CHANNEL_ROTATION) {
            Angles *new_rotation = angles_at(dest->rotations, frame);
            Angles *rotation = angles_at(source->rotations, index);
            dest->channels |= CHANNEL_ROTATION;
            njMemCopy(new_rotation, rotation, sizeof(Angles));
        } else {
            dest->channels &= ~CHANNEL_ROTATION;
        }
        if (source->channels & CHANNEL_SCALE) {
            Vec3 *new_scale = vec_at(dest->scales, frame);
            Vec3 *scale = vec_at(source->scales, index);
            dest->channels |= CHANNEL_SCALE;
            *new_scale = *scale;
        } else {
            dest->channels &= ~CHANNEL_SCALE;
        }
        ++*out;
        ++*src;
        if (model->child) {
            copy_angles(model->child, out, frame, src, index);
        }
        model = model->sibling;
    }
}
