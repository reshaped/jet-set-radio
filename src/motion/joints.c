/* transform.h's joint transforms, out of line */
#include "motion/transform.h"

void apply_position(Model *model, Vec3 *keys, MotionState *state)
{
    transform_position(model, keys, state);
}

void apply_rotation(Model *model, Angles *keys, MotionState *state)
{
    transform_rotation(model, keys, state);
}

void apply_scale(Model *model, Vec3 *keys, MotionState *state)
{
    transform_scale(model, keys, state);
}

void apply_quaternion(Model *model, Quaternion *keys, MotionState *state)
{
    transform_quaternion(model, keys, state);
}

void apply_short_rotation(Model *model, ShortAngles *keys, MotionState *state)
{
    transform_short_rotation(model, keys, state);
}
