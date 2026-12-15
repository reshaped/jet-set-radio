#ifndef JGR_TRANSFORM_H
#define JGR_TRANSFORM_H

#include "motion/motion.h"

/* motion.h's apply_ functions, inline: transform_position is apply_position,
 * and so on. joints.c defines the apply_ functions from these */
static inline void transform_position(Model *model, Vec3 *keys,
                                      MotionState *state)
{
    Vec3 value;
    if (state->track->channels & CHANNEL_POSITION) {
        interpolate_vector(&value, vec_at(keys, state->first),
                           vec_at(keys, state->second), state->weight);
        njTranslateEx(&value);
    } else if (!(model->flags & MODEL_UNIT_POSITION)) {
        njTranslateEx(&model->position);
    }
}

static inline void transform_rotation(Model *model, Angles *keys,
                                      MotionState *state)
{
    Angles value;
    if (state->track->channels & CHANNEL_ROTATION) {
        interpolate_angles(&value, angles_at(keys, state->first),
                           angles_at(keys, state->second), state->weight);
        njRotateEx(&value, 0);
    } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
        njRotateEx(&model->rotation, 0);
    }
}

static inline void transform_scale(Model *model, Vec3 *keys, MotionState *state)
{
    Vec3 value;
    if (state->track->channels & CHANNEL_SCALE) {
        interpolate_vector(&value, vec_at(keys, state->first),
                           vec_at(keys, state->second), state->weight);
        njScaleEx(&value);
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
        interpolate_short_angles(&value, short_angles_at(keys, state->first),
                                 short_angles_at(keys, state->second),
                                 state->weight);
        njRotateEx(&value, 0);
    } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
        njRotateEx(&model->rotation, 0);
    }
}

#endif
