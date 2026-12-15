#include "ninja_memory.h"
#include "motion/mix.h"
#include "task/pool.h"

void mix_position(Model *model, Vec3 *out, Vec3 *base_keys, MotionState *base,
                  Vec3 *other_keys, MotionState *other, float weight)
{
    Vec3 base_value, other_value;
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
                           vec_at(other_keys, other->second), other->weight);
    } else if (model->flags & MODEL_UNIT_POSITION) {
        clear_bytes(&other_value, sizeof(Vec3));
    } else {
        njMemCopy4(&other_value, &model->position, sizeof(Vec3) / 4);
    }
    interpolate_vector(out, &base_value, &other_value, weight);
}

void mix_rotation(Model *model, Angles *out, Angles *base_keys,
                  MotionState *base, Angles *other_keys, MotionState *other,
                  float weight)
{
    Angles base_value, other_value;
    if (base->track->channels & CHANNEL_ROTATION) {
        interpolate_angles(&base_value, angles_at(base_keys, base->first),
                           angles_at(base_keys, base->second), base->weight);
    } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
        njMemCopy(&base_value, &model->rotation, sizeof(Angles));
    } else {
        clear_bytes(&base_value, sizeof(Angles));
    }
    if (other->track->channels & CHANNEL_ROTATION) {
        interpolate_angles(&other_value, angles_at(other_keys, other->first),
                           angles_at(other_keys, other->second), other->weight);
    } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
        njMemCopy(&other_value, &model->rotation, sizeof(Angles));
    } else {
        clear_bytes(&other_value, sizeof(Angles));
    }
    interpolate_angles(out, &base_value, &other_value, weight);
}

void mix_scale(Model *model, Vec3 *out, Vec3 *base_keys, MotionState *base,
               Vec3 *other_keys, MotionState *other, float weight)
{
    Vec3 base_value, other_value;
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
                           vec_at(other_keys, other->second), other->weight);
    } else if (model->flags & MODEL_UNIT_SCALE) {
        other_value.x = other_value.y = other_value.z = 1;
    } else {
        other_value = model->scale;
    }
    interpolate_vector(out, &base_value, &other_value, weight);
}

void mix_short_rotation(Model *model, Angles *out, ShortAngles *base_keys,
                        MotionState *base, ShortAngles *other_keys,
                        MotionState *other, float weight)
{
    Angles base_value, other_value;
    ShortAngles base_short, other_short;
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
    interpolate_short_angles(out, &base_short, &other_short, weight);
}
