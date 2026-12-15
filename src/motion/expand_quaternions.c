#include "ninja_memory.h"
#include "motion/expand.h"
#include "task/pool.h"

#define VECTOR_BYTES(n) ((((n) << 1) + (unsigned)(n)) * 4)

Motion *expand_quaternions(KeyMotion *source, unsigned count)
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
    QuaternionKey *rotation;
    unsigned frame;
    char *data;
    unsigned i;
    QuaternionTrack *sparse = source->tracks;
    for (i = 0; i < count; ++i, ++sparse) {
        if (sparse->position_count) {
            size += VECTOR_BYTES(source->frames);
        }
        if (sparse->rotation_count) {
            size += sizeof(Quaternion) * source->frames;
        }
    }
    motion = syMalloc(size);
    if (!motion) {
        return 0;
    }
    clear_bytes(motion, size);
    motion->index = CHANNEL_POSITION | CHANNEL_QUATERNION;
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
#ifdef NONMATCHING
            for (frame = 0; frame < source->frames;
                 ++frame, data += sizeof(Vec3)) {
#else
            /* @bug the original steps to the next position key on every frame,
             * and a second time at that key's frame. where a track has no
             * more keys than frames, it reads past the last */
            for (frame = 0; frame < source->frames;
                 ++frame, data += sizeof(Vec3), ++position) {
#endif
                njMemCopy(data, &position->value, sizeof(Vec3));
                if (NEXT_KEY_AT(sparse, position, frame + 1)) {
                    ++position;
                }
            }
        }
        if (rotation) {
            track->channels |= CHANNEL_QUATERNION;
            track->rotations = (void *)data;
            for (frame = 0; frame < source->frames;
                 ++frame, data += sizeof(Quaternion)) {
                njMemCopy(data, &rotation->value, sizeof(Quaternion));
                if (NEXT_KEY_AT(sparse, rotation, frame + 1)) {
                    ++rotation;
                }
            }
        }
    }
    return motion;
}
