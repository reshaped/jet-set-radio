#include "motion/keyframes.h"

/* the port refuses a negative index. the original compares unsigned, so an
 * index of -1 passes and reads the key before the first */
#ifdef NONMATCHING
#define SCRIPT_TRACK_INVALID(keys, index, count)                               \
    (!(keys) || (index) < 0 || (unsigned)((index) + 1) >= (count))
#else
#define SCRIPT_TRACK_INVALID(keys, index, count)                               \
    (!(keys) || (index) + 1 >= (count))
#endif

/* define name(motion, out, frame). it sets *out to the blend of the channel's
 * keys floor(frame) and floor(frame) + 1, and returns 1. the keys' frame fields
 * go unread. it returns 0, leaving *out alone, where the channel has no keys or
 * none after floor(frame). the motion's first track is read as a ScaleTrack,
 * whatever its channels */
#define SCRIPT_TRACK(name, field, key, output)                                 \
    int name(KeyMotion *motion, output *out, float frame)                      \
    {                                                                          \
        int index = (int)floorf(frame);                                        \
        float fraction = frame - index;                                        \
        float weight = 1.0F - fraction;                                        \
        ScaleTrack *track = motion->tracks;                                    \
        key *keys = track->field##s;                                           \
        unsigned count = track->field##_count;                                 \
        if (SCRIPT_TRACK_INVALID(keys, index, count))                          \
            return 0;                                                          \
        out->x =                                                               \
            keys[index].value.x * weight + keys[index + 1].value.x * fraction; \
        out->y =                                                               \
            keys[index].value.y * weight + keys[index + 1].value.y * fraction; \
        out->z =                                                               \
            keys[index].value.z * weight + keys[index + 1].value.z * fraction; \
        return 1;                                                              \
    }

SCRIPT_TRACK(sample_script_position, position, VectorKey, Vec3)
SCRIPT_TRACK(sample_script_rotation, rotation, RotationKey, Angles)
SCRIPT_TRACK(sample_script_scale, scale, VectorKey, Vec3)
