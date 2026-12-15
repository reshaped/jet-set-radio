#include "motion/allocate.h"
#include "motion/sampling.h"
#include "task/pool.h"

#define VECTOR_BYTES(n) ((((n) << 1) + (unsigned)(n)) * 4)
#define SHORT_BYTES(n) ((((n) << 1) + (n)) * 2 + (unsigned)(((n) & 1) * 2))

/* the most frames Motion.frames holds */
#define MOTION_FRAMES_MAX 65535

/* each allocator returns one zeroed syMalloc block, or 0 where syMalloc fails.
 * the block holds the Motion, whose index is the allocator's channels, then
 * count tracks with no channel set. each track's position, rotation and scale
 * keys follow in turn, frames of each. an odd number of short rotations takes
 * 2 bytes of padding. it keeps the scale keys after them 4-byte aligned */
typedef Motion *(*MotionAllocator)(unsigned frames, unsigned count);
Motion *allocate_angle_tracks(unsigned frames, unsigned count);
Motion *allocate_quaternion_tracks(unsigned frames, unsigned count);
Motion *allocate_short_tracks(unsigned frames, unsigned count);

MotionAllocator motion_allocators[MOTION_FORMAT_COUNT] = {
    allocate_angle_tracks, allocate_quaternion_tracks, allocate_short_tracks};

void count_joints(Model *model, unsigned *count)
{
    while (model) {
        ++*count;
        if (model->child) {
            count_joints(model->child, count);
        }
        model = model->sibling;
    }
}

Motion *allocate_motion(Model *model, Motion *source, unsigned frames)
{
    unsigned count = 0;
#ifdef NONMATCHING
    int format = source ? motion_format(source->index) : -1;
    unsigned stride;
    if (format < 0 || !frames || frames > MOTION_FRAMES_MAX) {
        return 0;
    }
    count_joints(model, &count);
    stride = sizeof(MotionTrack) + 2 * VECTOR_BYTES(frames);
    if (format == MOTION_SHORT) {
        stride += SHORT_BYTES(frames);
    } else if (format == MOTION_QUATERNION) {
        stride += sizeof(Quaternion) * frames;
    } else {
        stride += VECTOR_BYTES(frames);
    }
    if (count > (~0U - sizeof(Motion)) / stride) {
        return 0;
    }
    return motion_allocators[format](frames, count);
#else
    count_joints(model, &count);
    if (source->index >= MOTION_INDEX_LIMIT) {
        return 0;
    }
    return motion_allocators[motion_formats[source->index]](frames, count);
#endif
}

/* the size loop adds two tracks a pass while more than two remain. it then adds
 * the rest one at a time. the goto puts the jump into the remainder loop after
 * the return, where the original's code has it */
#pragma opt_unroll_loops off
#define ALLOCATE_TRACKS(name, channels, rotation_bytes)                        \
    Motion *name(unsigned frames, unsigned count)                              \
    {                                                                          \
        char *data;                                                            \
        MotionTrack *track;                                                    \
        unsigned i;                                                            \
        unsigned size = sizeof(Motion) + sizeof(MotionTrack) * count;          \
        Motion *motion;                                                        \
        i = 0;                                                                 \
        if (i < count) {                                                       \
            unsigned pair_limit = count - 2;                                   \
            if (count > 2) {                                                   \
                do {                                                           \
                    size += VECTOR_BYTES(frames);                              \
                    size += rotation_bytes(frames);                            \
                    size += VECTOR_BYTES(frames);                              \
                    size += VECTOR_BYTES(frames);                              \
                    size += rotation_bytes(frames);                            \
                    size += VECTOR_BYTES(frames);                              \
                    i += 2;                                                    \
                } while (i < pair_limit);                                      \
            }                                                                  \
            goto remainder;                                                    \
            do {                                                               \
                size += VECTOR_BYTES(frames);                                  \
                size += rotation_bytes(frames);                                \
                size += VECTOR_BYTES(frames);                                  \
                ++i;                                                           \
            test_tail:;                                                        \
            } while (i < count);                                               \
        }                                                                      \
        motion = syMalloc(size);                                               \
        if (!motion)                                                           \
            return 0;                                                          \
        clear_bytes(motion, size);                                             \
        motion->index = channels;                                              \
        motion->frames = frames;                                               \
        track = (MotionTrack *)(motion + 1);                                   \
        motion->tracks = track;                                                \
        data = (char *)track + count * sizeof(MotionTrack);                    \
        for (i = 0; i < count; ++i, ++track) {                                 \
            track->positions = (Vec3 *)data;                                   \
            data += VECTOR_BYTES(frames);                                      \
            track->rotations = data;                                           \
            data += rotation_bytes(frames);                                    \
            track->scales = (Vec3 *)data;                                      \
            data += VECTOR_BYTES(frames);                                      \
        }                                                                      \
        return motion;                                                         \
    remainder:                                                                 \
        goto test_tail;                                                        \
    }

#define QUATERNION_BYTES(n) (sizeof(Quaternion) * (n))

ALLOCATE_TRACKS(allocate_angle_tracks,
                CHANNEL_POSITION | CHANNEL_ROTATION | CHANNEL_SCALE,
                VECTOR_BYTES)
ALLOCATE_TRACKS(allocate_quaternion_tracks,
                CHANNEL_POSITION | CHANNEL_QUATERNION | CHANNEL_SCALE,
                QUATERNION_BYTES)
ALLOCATE_TRACKS(allocate_short_tracks,
                CHANNEL_POSITION | CHANNEL_SHORT_ANGLES | CHANNEL_SCALE,
                SHORT_BYTES)
