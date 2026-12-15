#include "ninja_memory.h"
#include "motion/expand.h"
#include "task/pool.h"

#define VECTOR_BYTES(n) ((((n) << 1) + (unsigned)(n)) * 4)

Motion *expand_quaternion_scales(KeyMotion *source, unsigned count)
{
#ifdef NONMATCHING
    if (!can_expand_motion(source, count)) {
        return 0;
    }
#endif
    unsigned size = sizeof(Motion) + sizeof(MotionTrack) * count;
    Motion *motion;
    VectorKey *position;
    QuaternionKey *rotation;
    VectorKey *scale;
    unsigned position_frame, rotation_frame, scale_frame;
    char *data;
    MotionTrack *track;
    unsigned i;
    QuaternionScaleTrack *sparse = source->tracks;
    for (i = 0; i < count; ++i, ++sparse) {
        if (sparse->position_count) {
            size += VECTOR_BYTES(source->frames);
        }
        if (sparse->rotation_count) {
            size += sizeof(Quaternion) * source->frames;
        }
        if (sparse->scale_count) {
            size += VECTOR_BYTES(source->frames);
        }
    }
    motion = syMalloc(size);
    if (!motion) {
        return 0;
    }
    clear_bytes(motion, size);
    motion->index = CHANNEL_POSITION | CHANNEL_SCALE | CHANNEL_QUATERNION;
    motion->frames = source->frames;
    track = (MotionTrack *)(motion + 1);
    data = (char *)track + sizeof(MotionTrack) * count;
    sparse = source->tracks;
    motion->tracks = track;
    for (i = 0; i < count; ++i, ++sparse, ++track) {
        position = CHANNEL_KEYS(sparse, position);
        rotation = CHANNEL_KEYS(sparse, rotation);
        scale = CHANNEL_KEYS(sparse, scale);
        if (position) {
            track->channels |= CHANNEL_POSITION;
            track->positions = (void *)data;
            for (position_frame = 0; position_frame < source->frames;
                 ++position_frame, data += sizeof(Vec3)) {
                njMemCopy(data, &position->value, sizeof(Vec3));
                if (NEXT_KEY_AT(sparse, position, position_frame + 1)) {
                    ++position;
                }
            }
        }
        if (rotation) {
            track->channels |= CHANNEL_QUATERNION;
            track->rotations = (void *)data;
            for (rotation_frame = 0; rotation_frame < source->frames;
                 ++rotation_frame, data += sizeof(Quaternion)) {
                njMemCopy(data, &rotation->value, sizeof(Quaternion));
                if (NEXT_KEY_AT(sparse, rotation, rotation_frame + 1)) {
                    ++rotation;
                }
            }
        }
        if (scale) {
            track->channels |= CHANNEL_SCALE;
            track->scales = (void *)data;
            for (scale_frame = 0; scale_frame < source->frames;
                 ++scale_frame, data += sizeof(Vec3)) {
                njMemCopy(data, &SCALE_VALUE(position, scale), sizeof(Vec3));
                if (NEXT_KEY_AT(sparse, scale, scale_frame + 1)) {
                    ++scale;
                }
            }
        }
    }
    return motion;
}
