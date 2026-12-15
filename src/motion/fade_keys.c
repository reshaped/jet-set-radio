#include "ninja_memory.h"
#include "motion/fade.h"
#include "task/pool.h"
#ifdef NONMATCHING
#include "motion/angles.h"

static inline int blend_short_arc(int a, int b, float weight)
{
    int delta = b - a;
    if (delta > ANGLE_HALF_TURN) {
        delta -= ANGLE_FULL_TURN;
    } else if (delta < -ANGLE_HALF_TURN) {
        delta += ANGLE_FULL_TURN;
    }
    return delta * weight + a;
}
#endif

void fade_position(Model *model, Vec3 *base_keys, MotionState *base,
                   Vec3 *other_keys, MotionState *other, float weight)
{
    if ((base->track->channels & CHANNEL_POSITION) ||
        (other->track->channels & CHANNEL_POSITION)) {
        Vec3 value;
        Vec3 other_value, base_value;
        if (base->track->channels & CHANNEL_POSITION) {
            interpolate_vector(&base_value, vec_at(base_keys, base->first),
                               vec_at(base_keys, base->second), base->weight);
        } else if (model->flags & MODEL_UNIT_POSITION) {
            clear_bytes(&base_value, sizeof(Vec3));
        } else {
            njMemCopy4(&base_value, &model->position, sizeof(Vec3) / 4);
        }
        if (other->track->channels & CHANNEL_POSITION) {
            interpolate_vector(&other_value, vec_at(other_keys, other->first),
                               vec_at(other_keys, other->second),
                               other->weight);
        } else if (model->flags & MODEL_UNIT_POSITION) {
            clear_bytes(&other_value, sizeof(Vec3));
        } else {
            njMemCopy4(&other_value, &model->position, sizeof(Vec3) / 4);
        }
        interpolate_vector(&value, &base_value, &other_value, weight);
        njTranslateEx(&value);
    } else if (!(model->flags & MODEL_UNIT_POSITION)) {
        njTranslateEx(&model->position);
    }
}

void fade_rotation(Model *model, Angles *base_keys, MotionState *base,
                   Angles *other_keys, MotionState *other, float weight)
{
    if ((base->track->channels & CHANNEL_ROTATION) ||
        (other->track->channels & CHANNEL_ROTATION)) {
        Angles value;
        Angles other_value, base_value;
        if (base->track->channels & CHANNEL_ROTATION) {
            interpolate_angles(&base_value, angles_at(base_keys, base->first),
                               angles_at(base_keys, base->second),
                               base->weight);
        } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
            njMemCopy(&base_value, &model->rotation, sizeof(Angles));
        } else {
            clear_bytes(&base_value, sizeof(Angles));
        }
        if (other->track->channels & CHANNEL_ROTATION) {
            interpolate_angles(
                &other_value, angles_at(other_keys, other->first),
                angles_at(other_keys, other->second), other->weight);
        } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
            njMemCopy(&other_value, &model->rotation, sizeof(Angles));
        } else {
            clear_bytes(&other_value, sizeof(Angles));
        }
#ifdef NONMATCHING
        /* the port turns each axis the shorter way round */
        if (weight == 0) {
            njMemCopy4(&value, &base_value, sizeof(Angles) / 4);
        } else if (weight == 1) {
            njMemCopy4(&value, &other_value, sizeof(Angles) / 4);
        } else {
            value.x = blend_short_arc(base_value.x, other_value.x, weight);
            value.y = blend_short_arc(base_value.y, other_value.y, weight);
            value.z = blend_short_arc(base_value.z, other_value.z, weight);
        }
#else
        interpolate_angles(&value, &base_value, &other_value, weight);
#endif
        njRotateEx(&value, 0);
    } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
        njRotateEx(&model->rotation, 0);
    }
}

void fade_scale(Model *model, Vec3 *base_keys, MotionState *base,
                Vec3 *other_keys, MotionState *other, float weight)
{
    if ((base->track->channels & CHANNEL_SCALE) ||
        (other->track->channels & CHANNEL_SCALE)) {
        Vec3 value;
        Vec3 other_value, base_value;
        if (base->track->channels & CHANNEL_SCALE) {
            interpolate_vector(&base_value, vec_at(base_keys, base->first),
                               vec_at(base_keys, base->second), base->weight);
        } else if (model->flags & MODEL_UNIT_SCALE) {
            base_value.x = base_value.y = base_value.z = 1;
        } else {
            base_value = model->scale;
        }
        if (other->track->channels & CHANNEL_SCALE) {
            interpolate_vector(&other_value, vec_at(other_keys, other->first),
                               vec_at(other_keys, other->second),
                               other->weight);
        } else if (model->flags & MODEL_UNIT_SCALE) {
            other_value.x = other_value.y = other_value.z = 1;
        } else {
            other_value = model->scale;
        }
        interpolate_vector(&value, &base_value, &other_value, weight);
        njScaleEx(&value);
    } else if (!(model->flags & MODEL_UNIT_SCALE)) {
        njScaleEx(&model->scale);
    }
}

void fade_quaternion(Model *model, Quaternion *base_keys, MotionState *base,
                     Quaternion *other_keys, MotionState *other, float weight)
{
    if ((base->track->channels & CHANNEL_QUATERNION) ||
        (other->track->channels & CHANNEL_QUATERNION)) {
        Quaternion value;
        Quaternion other_value, base_value;
        if ((base->track->channels & CHANNEL_QUATERNION) &&
            (other->track->channels & CHANNEL_QUATERNION)) {
            interpolate_quaternion(&base_value, &base_keys[base->first],
                                   &base_keys[base->second], base->weight);
            interpolate_quaternion(&other_value, &other_keys[other->first],
                                   &other_keys[other->second], other->weight);
            interpolate_quaternion(&value, &base_value, &other_value, weight);
        } else if (base->track->channels & CHANNEL_QUATERNION) {
            interpolate_quaternion(&value, &base_keys[base->first],
                                   &base_keys[base->second], base->weight);
        } else if (other->track->channels & CHANNEL_QUATERNION) {
            interpolate_quaternion(&value, &other_keys[other->first],
                                   &other_keys[other->second], other->weight);
        }
        njQuaternionEx(&value);
    } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
        njRotateEx(&model->rotation, 0);
    }
}

void fade_short_rotation(Model *model, ShortAngles *base_keys,
                         MotionState *base, ShortAngles *other_keys,
                         MotionState *other, float weight)
{
    if ((base->track->channels & CHANNEL_SHORT_ANGLES) ||
        (other->track->channels & CHANNEL_SHORT_ANGLES)) {
        Angles value;
        ShortAngles other_short, base_short;
        Angles other_value, base_value;
        if (base->track->channels & CHANNEL_SHORT_ANGLES) {
            interpolate_short_angles(
                &base_value, short_angles_at(base_keys, base->first),
                short_angles_at(base_keys, base->second), base->weight);
        } else if (model->flags & MODEL_UNIT_ROTATION) {
            clear_bytes(&base_value, sizeof(Angles));
        } else {
            njMemCopy4(&base_value, &model->rotation, sizeof(Angles) / 4);
        }
        if (other->track->channels & CHANNEL_SHORT_ANGLES) {
            interpolate_short_angles(
                &other_value, short_angles_at(other_keys, other->first),
                short_angles_at(other_keys, other->second), other->weight);
        } else if (model->flags & MODEL_UNIT_ROTATION) {
            clear_bytes(&other_value, sizeof(Angles));
        } else {
            njMemCopy4(&other_value, &model->rotation, sizeof(Angles) / 4);
        }
        base_short.x = base_value.x;
        base_short.y = base_value.y;
        base_short.z = base_value.z;
        other_short.x = other_value.x;
        other_short.y = other_value.y;
        other_short.z = other_value.z;
        interpolate_short_angles(&value, &base_short, &other_short, weight);
        njRotateEx(&value, 0);
    } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
        njRotateEx(&model->rotation, 0);
    }
}
