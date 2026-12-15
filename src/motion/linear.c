#include "motion/key_draw.h"
#include "motion/blend.h"

#pragma opt_lifetimes off
static inline void linear_vector(Vec3 *value, VectorKey *key, unsigned count,
                                 KeyState *state)
{
    VectorKey *previous, *current;
#ifdef NONMATCHING
    int held = held_key(key->frame, key[count - 1].frame, count, state);
    if (held >= 0) {
        *value = key[held].value;
        return;
    }
#endif
    if (!state->second) {
        previous = &key[count - 1];
        interpolate_vector(value, &previous->value, &key->value, state->weight);
    } else {
        current = key;
        while (current->frame < state->second) {
            ++current;
        }
        previous = current - 1;
        interpolate_vector(value, &previous->value, &current->value,
                           (state->weight + state->first - previous->frame) /
                               (current->frame - previous->frame));
    }
}

void linear_position(Model *model, VectorKey *key, KeyState *state,
                     unsigned count)
{
    Vec3 value;
    if (HAS_KEYS(key, count)) {
        linear_vector(&value, key, count, state);
        njTranslateEx(&value);
    } else if (!(model->flags & MODEL_UNIT_POSITION)) {
        njTranslateEx(&model->position);
    }
}

void linear_rotation(Model *model, RotationKey *key, KeyState *state,
                     unsigned count)
{
    Angles value;
    RotationKey *previous, *current;
    RotationKey *left;
    float t;
    if (HAS_KEYS(key, count)) {
#ifdef NONMATCHING
        int held = held_key(key->frame, key[count - 1].frame, count, state);
        if (held >= 0) {
            value = key[held].value;
            njRotateEx(&value, 0);
            return;
        }
#endif
        if (!state->second) {
            previous = &key[count - 1];
            blend_angles(&value, &previous->value, &key->value, state->weight);
        } else {
            current = key;
            while (current->frame < state->second) {
                ++current;
            }
            left = current - 1;
            previous = left;
            t = (state->weight + state->first - current[-1].frame) /
                (current->frame - current[-1].frame);
            blend_angles(&value, &previous->value, &current->value, t);
        }
        njRotateEx(&value, 0);
    } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
        njRotateEx(&model->rotation, 0);
    }
}

void linear_scale(Model *model, VectorKey *key, KeyState *state, unsigned count)
{
    Vec3 value;
    if (HAS_KEYS(key, count)) {
        linear_vector(&value, key, count, state);
        njScaleEx(&value);
    } else if (!(model->flags & MODEL_UNIT_SCALE)) {
        njScaleEx(&model->scale);
    }
}
