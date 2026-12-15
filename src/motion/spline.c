/* the spline samplers. the four keys around a sample are a cubic Bezier's
 * control points. previous and current are the middle two. t runs from 0 at
 * previous to 1 at current. the curve is sampled at (t + 1) / 3, in its middle
 * third. a sample at a key's frame therefore weighs all four keys. a sample
 * that wraps to the motion's start blends the last key and the first linearly
 */
#include "motion/key_draw.h"
#include "motion/blend.h"

void njCubicBezierSpline(float *input, float *output, void *params,
                         float frame);

#define ONE_THIRD 0.3333F

static inline void angle_vector(Vec3 *dst, Angles *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

/* an end key of the channel stands in for the control point past it.
 * FIRST_KEY says whether previous is the first key, and LAST_KEY whether
 * current is the last */
#ifdef NONMATCHING
#define FIRST_KEY(previous, key, state) ((previous) == (key))
#define LAST_KEY(current, key, count) ((current) == (key) + (count) - 1)
#else
/* @bug FIRST_KEY tests whether the sample's frame is 0, and LAST_KEY whether
 * current's frame is count - 1. that finds the last key only in a channel
 * keyed at every frame from 0. in any other, a sample between the last two
 * keys reads the key past them. where the first two keys lie more than a
 * frame apart, a sample between them past frame 0 reads the key before
 * them */
#define FIRST_KEY(previous, key, state) (!(state)->first)
#define LAST_KEY(current, key, count) ((current)->frame == (count) - 1)
#endif
void spline_position(Model *model, VectorKey *key, KeyState *state,
                     unsigned count)
{
    Vec3 value;
    if (HAS_KEYS(key, count)) {
        VectorKey *previous, *current = key;
        Vec3 control[4];
        float t;
#ifdef NONMATCHING
        int held = held_key(key->frame, key[count - 1].frame, count, state);
        if (held >= 0) {
            value = key[held].value;
            njTranslateEx(&value);
            return;
        }
#endif
        if (!state->second) {
            previous = &key[count - 1];
            interpolate_vector(&value, &previous->value, &key->value,
                               state->weight);
        } else {
            while (current->frame < state->second) {
                ++current;
            }
            previous = current - 1;
            t = (state->weight + state->first - previous->frame) /
                (current->frame - previous->frame);
            t = (t + 1) * ONE_THIRD;
            njMemCopy4(&control[1], &previous->value, sizeof(Vec3) / 4);
            njMemCopy4(&control[2], &current->value, sizeof(Vec3) / 4);
            if (FIRST_KEY(previous, key, state)) {
                njMemCopy4(&control[0], &previous->value, sizeof(Vec3) / 4);
            } else {
                njMemCopy4(&control[0], &previous[-1].value, sizeof(Vec3) / 4);
            }
            if (LAST_KEY(current, key, count)) {
                njMemCopy4(&control[3], &current->value, sizeof(Vec3) / 4);
            } else {
                njMemCopy4(&control[3], &(++current)->value, sizeof(Vec3) / 4);
            }
            njCubicBezierSpline(&control[0].x, &value.x, 0, t);
        }
        njTranslateEx(&value);
    } else if (!(model->flags & MODEL_UNIT_POSITION)) {
        njTranslateEx(&model->position);
    }
}

void spline_rotation(Model *model, RotationKey *key, KeyState *state,
                     unsigned count)
{
    Angles value;
    RotationKey *previous;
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
            Vec3 control[4], result;
            RotationKey *current = key;
            while (current->frame < state->second) {
                ++current;
            }
            previous = current - 1;
            t = (state->weight + state->first - previous->frame) /
                (current->frame - previous->frame);
            t = (t + 1) * ONE_THIRD;
            angle_vector(&control[1], &previous->value);
            angle_vector(&control[2], &current->value);
            if (FIRST_KEY(previous, key, state)) {
                angle_vector(&control[0], &previous->value);
            } else {
                angle_vector(&control[0], &previous[-1].value);
            }
            if (LAST_KEY(current, key, count)) {
                angle_vector(&control[3], &current->value);
            } else {
                RotationKey *next = current + 1;
                angle_vector(&control[3], &next->value);
            }
            njCubicBezierSpline(&control[0].x, &result.x, 0, t);
            value.x = result.x;
            value.y = result.y;
            value.z = result.z;
        }
        njRotateEx(&value, 0);
    } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
        njRotateEx(&model->rotation, 0);
    }
}

void spline_scale(Model *model, VectorKey *key, KeyState *state, unsigned count)
{
    Vec3 value;
    if (HAS_KEYS(key, count)) {
        VectorKey *previous, *current = key;
        Vec3 control[4];
        float t;
#ifdef NONMATCHING
        int held = held_key(key->frame, key[count - 1].frame, count, state);
        if (held >= 0) {
            value = key[held].value;
            njScaleEx(&value);
            return;
        }
#endif
        if (!state->second) {
            previous = &key[count - 1];
            interpolate_vector(&value, &previous->value, &key->value,
                               state->weight);
        } else {
            while (current->frame < state->second) {
                ++current;
            }
            previous = current - 1;
            t = (state->weight + state->first - previous->frame) /
                (current->frame - previous->frame);
            t = (t + 1) * ONE_THIRD;
            njMemCopy4(&control[1], &previous->value, sizeof(Vec3) / 4);
            njMemCopy4(&control[2], &current->value, sizeof(Vec3) / 4);
            if (FIRST_KEY(previous, key, state)) {
                njMemCopy4(&control[0], &previous->value, sizeof(Vec3) / 4);
            } else {
                njMemCopy4(&control[0], &previous[-1].value, sizeof(Vec3) / 4);
            }
            if (LAST_KEY(current, key, count)) {
                njMemCopy4(&control[3], &current->value, sizeof(Vec3) / 4);
            } else {
                njMemCopy4(&control[3], &(++current)->value, sizeof(Vec3) / 4);
            }
            njCubicBezierSpline(&control[0].x, &value.x, 0, t);
        }
        njScaleEx(&value);
    } else if (!(model->flags & MODEL_UNIT_SCALE)) {
        njScaleEx(&model->scale);
    }
}
