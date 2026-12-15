#ifndef JGR_COLLISION_KEYFRAMES_H
#define JGR_COLLISION_KEYFRAMES_H

#include "collision/motion.h"
#include "motion/keyframes.h"

extern const int body_track_formats[KEY_CHANNEL_COUNT],
    group_track_formats[KEY_CHANNEL_COUNT];

static inline void key_position(CollisionModel *node, VectorKey *keys,
                                unsigned count, KeyState *state)
{
    Vec3 value;
    if (HAS_KEYS(keys, count)) {
        sample_vector(&value, keys, count, state);
        njTranslateEx(&value);
    } else {
        njTranslateEx(&node->position);
    }
}

static inline void key_rotation(CollisionModel *node, RotationKey *keys,
                                unsigned count, KeyState *state)
{
    Angles value;
    if (HAS_KEYS(keys, count)) {
        sample_angles(&value, keys, count, state);
        njRotateEx(&value, 0);
    } else {
        njRotateEx(&node->rotation, 0);
    }
}

static inline void key_scale(CollisionModel *node, VectorKey *keys,
                             unsigned count, KeyState *state)
{
    Vec3 value;
    if (HAS_KEYS(keys, count)) {
        sample_vector(&value, keys, count, state);
        njScaleEx(&value);
    } else {
        njScaleEx(&node->scale);
    }
}

#endif
