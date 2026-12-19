#ifndef JGR_TRANSFORM_H
#define JGR_TRANSFORM_H

#include "motion/motion.h"

#if defined(NONMATCHING) && SHINE_SCENERY
/* Joint attachments often sample a baked pose at frame zero.
 * Use the key in place, keeping the scratch vector for fractional frames. */
static inline Vec3 *sample_dense_vector(Vec3 *keys, MotionState *state,
                                        Vec3 *scratch)
{
    Vec3 *a = vec_at(keys, state->first);
    if (state->weight == 0) {
        return a;
    }
    interpolate_vector(scratch, a, vec_at(keys, state->second), state->weight);
    return scratch;
}

static inline Angles *sample_dense_angles(Angles *keys, MotionState *state,
                                          Angles *scratch)
{
    Angles *a = angles_at(keys, state->first);
    if (state->weight == 0) {
        return a;
    }
    interpolate_angles(scratch, a, angles_at(keys, state->second),
                       state->weight);
    return scratch;
}

static inline void sample_dense_short(ShortAngles *keys, MotionState *state,
                                      Angles *out)
{
    ShortAngles *a = short_angles_at(keys, state->first);
    if (state->weight == 0) {
        *out = (Angles){a->x, a->y, a->z};
        return;
    }
    interpolate_short_angles(out, a, short_angles_at(keys, state->second),
                             state->weight);
}
#endif

/* motion.h's apply_ functions, inline: transform_position is apply_position,
 * and so on. joints.c defines the apply_ functions from these */
static inline void transform_position(Model *model, Vec3 *keys,
                                      MotionState *state)
{
    Vec3 value;
    if (state->track->channels & CHANNEL_POSITION) {
#if defined(NONMATCHING) && SHINE_SCENERY
        njTranslateEx(sample_dense_vector(keys, state, &value));
#else
        interpolate_vector(&value, vec_at(keys, state->first),
                           vec_at(keys, state->second), state->weight);
        njTranslateEx(&value);
#endif
    } else if (!(model->flags & MODEL_UNIT_POSITION)) {
        njTranslateEx(&model->position);
    }
}

static inline void transform_rotation(Model *model, Angles *keys,
                                      MotionState *state)
{
    Angles value;
    if (state->track->channels & CHANNEL_ROTATION) {
#if defined(NONMATCHING) && SHINE_SCENERY
        njRotateEx(sample_dense_angles(keys, state, &value), 0);
#else
        interpolate_angles(&value, angles_at(keys, state->first),
                           angles_at(keys, state->second), state->weight);
        njRotateEx(&value, 0);
#endif
    } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
        njRotateEx(&model->rotation, 0);
    }
}

static inline void transform_scale(Model *model, Vec3 *keys, MotionState *state)
{
    Vec3 value;
    if (state->track->channels & CHANNEL_SCALE) {
#if defined(NONMATCHING) && SHINE_SCENERY
        njScaleEx(sample_dense_vector(keys, state, &value));
#else
        interpolate_vector(&value, vec_at(keys, state->first),
                           vec_at(keys, state->second), state->weight);
        njScaleEx(&value);
#endif
    } else if (!(model->flags & MODEL_UNIT_SCALE)) {
        njScaleEx(&model->scale);
    }
}

static inline void transform_quaternion(Model *model, Quaternion *keys,
                                        MotionState *state)
{
    Quaternion value;
    if (state->track->channels & CHANNEL_QUATERNION) {
        interpolate_quaternion(&value, &keys[state->first],
                               &keys[state->second], state->weight);
        njQuaternionEx(&value);
    } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
        njRotateEx(&model->rotation, 0);
    }
}

static inline void transform_short_rotation(Model *model, ShortAngles *keys,
                                            MotionState *state)
{
    Angles value;
    if (state->track->channels & CHANNEL_SHORT_ANGLES) {
#if defined(NONMATCHING) && SHINE_SCENERY
        sample_dense_short(keys, state, &value);
#else
        interpolate_short_angles(&value, short_angles_at(keys, state->first),
                                 short_angles_at(keys, state->second),
                                 state->weight);
#endif
        njRotateEx(&value, 0);
    } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
        njRotateEx(&model->rotation, 0);
    }
}

#endif
