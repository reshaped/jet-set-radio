#include "ninja_memory.h"
#include "motion/expand.h"
#include "task/pool.h"

TrackExpander track_expanders[TRACK_EXPANDER_COUNT] = {
    expand_positions, expand_rotations, expand_scales, expand_quaternions,
    expand_quaternion_scales};

#define VECTOR_BYTES(n) ((((n) << 1) + (unsigned)(n)) * 4)

Motion *expand_positions(KeyMotion *source, unsigned count)
{
#ifdef NONMATCHING
    if (!can_expand_motion(source, count)) {
        return 0;
    }
#endif
    unsigned size = sizeof(Motion) + sizeof(MotionTrack) * count;
    Motion *motion;
    MotionTrack *track;
    VectorKey *position;
    unsigned frame;
    char *data;
    unsigned i;
    PositionTrack *sparse = source->tracks;
    for (i = 0; i < count; ++i, ++sparse) {
        if (sparse->position_count) {
            size += VECTOR_BYTES(source->frames);
        }
    }
    motion = syMalloc(size);
    if (!motion) {
        return 0;
    }
    clear_bytes(motion, size);
    motion->index = CHANNEL_POSITION;
    motion->frames = source->frames;
    track = (MotionTrack *)(motion + 1);
    data = (char *)track + sizeof(MotionTrack) * count;
    sparse = source->tracks;
    motion->tracks = track;
    for (i = 0; i < count; ++i, ++sparse, ++track) {
        position = CHANNEL_KEYS(sparse, position);
        if (position) {
            track->channels |= CHANNEL_POSITION;
            track->positions = (void *)data;
            for (frame = 0; frame < source->frames;
                 ++frame, data += sizeof(Vec3)) {
                njMemCopy(data, &position->value, sizeof(Vec3));
                if (NEXT_KEY_AT(sparse, position, frame + 1)) {
                    ++position;
                }
            }
        }
    }
    return motion;
}

Motion *expand_rotations(KeyMotion *source, unsigned count)
{
#ifdef NONMATCHING
    if (!can_expand_motion(source, count)) {
        return 0;
    }
#endif
    unsigned size = sizeof(Motion) + sizeof(MotionTrack) * count;
    Motion *motion;
    MotionTrack *track;
    VectorKey *position;
    RotationKey *rotation;
    unsigned frame;
    char *data;
    unsigned i;
    RotationTrack *sparse = source->tracks;
    for (i = 0; i < count; ++i, ++sparse) {
        if (sparse->position_count) {
            size += VECTOR_BYTES(source->frames);
        }
        if (sparse->rotation_count) {
            size += VECTOR_BYTES(source->frames);
        }
    }
    motion = syMalloc(size);
    if (!motion) {
        return 0;
    }
    clear_bytes(motion, size);
    motion->index = CHANNEL_POSITION | CHANNEL_ROTATION;
    motion->frames = source->frames;
    track = (MotionTrack *)(motion + 1);
    data = (char *)track + sizeof(MotionTrack) * count;
    sparse = source->tracks;
    motion->tracks = track;
    for (i = 0; i < count; ++i, ++sparse, ++track) {
        position = CHANNEL_KEYS(sparse, position);
        rotation = CHANNEL_KEYS(sparse, rotation);
        if (position) {
            track->channels |= CHANNEL_POSITION;
            track->positions = (void *)data;
            for (frame = 0; frame < source->frames;
                 ++frame, data += sizeof(Vec3)) {
                njMemCopy(data, &position->value, sizeof(Vec3));
                if (NEXT_KEY_AT(sparse, position, frame + 1)) {
                    ++position;
                }
            }
        }
        if (rotation) {
            track->channels |= CHANNEL_ROTATION;
            track->rotations = (void *)data;
            for (frame = 0; frame < source->frames;
                 ++frame, data += sizeof(Angles)) {
                njMemCopy(data, &rotation->value, sizeof(Angles));
                if (NEXT_KEY_AT(sparse, rotation, frame + 1)) {
                    ++rotation;
                }
            }
        }
    }
    return motion;
}
