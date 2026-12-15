#include "ninja_memory.h"
#include "motion/add.h"

void apply_additive_position(Model *model, MotionState *base,
                             MotionState *overlay)
{
    if (base->track->channels & CHANNEL_POSITION) {
        Vec3 value;
        Vec3 *keys = base->track->positions;
        interpolate_vector(&value, vec_at(keys, base->first),
                           vec_at(keys, base->second), base->weight);
        njTranslateEx(&value);
    } else if (!(model->flags & MODEL_UNIT_POSITION)) {
        njTranslateEx(&model->position);
    }
    if (overlay->track->channels & CHANNEL_POSITION) {
        Vec3 delta;
        Vec3 *keys = overlay->track->positions;
        interpolate_vector(&delta, vec_at(keys, overlay->first),
                           vec_at(keys, overlay->second), overlay->weight);
        njTranslateEx(&delta);
    }
}

void apply_additive_rotation(Model *model, MotionState *base,
                             MotionState *overlay)
{
    Angles value;
    if (base->track->channels & CHANNEL_ROTATION) {
        Angles *keys = base->track->rotations;
        interpolate_angles(&value, angles_at(keys, base->first),
                           angles_at(keys, base->second), base->weight);
    } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
        njMemCopy4(&value, &model->rotation, 3);
    } else {
        value.x = value.y = value.z = 0;
    }
    if (overlay->track->channels & CHANNEL_ROTATION) {
        Angles delta;
        Angles *keys = overlay->track->rotations;
        interpolate_angles(&delta, angles_at(keys, overlay->first),
                           angles_at(keys, overlay->second), overlay->weight);
        value.x += delta.x;
        value.y += delta.y;
        value.z += delta.z;
    }
    njRotateEx(&value, 0);
}

void apply_additive_scale(Model *model, MotionState *base, MotionState *overlay)
{
    if (base->track->channels & CHANNEL_SCALE) {
        Vec3 value;
        Vec3 *keys = base->track->scales;
        interpolate_vector(&value, vec_at(keys, base->first),
                           vec_at(keys, base->second), base->weight);
        njScaleEx(&value);
    } else if (!(model->flags & MODEL_UNIT_SCALE)) {
        njScaleEx(&model->scale);
    }
    if (overlay->track->channels & CHANNEL_SCALE) {
        Vec3 delta;
        Vec3 *keys = overlay->track->scales;
        interpolate_vector(&delta, vec_at(keys, overlay->first),
                           vec_at(keys, overlay->second), overlay->weight);
        njScaleEx(&delta);
    }
}

void apply_additive_short_rotation(Model *model, MotionState *base,
                                   MotionState *overlay)
{
    Angles value;
    if (base->track->channels & CHANNEL_SHORT_ANGLES) {
        ShortAngles *keys = base->track->rotations;
        interpolate_short_angles(&value, short_angles_at(keys, base->first),
                                 short_angles_at(keys, base->second),
                                 base->weight);
    } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
        njMemCopy4(&value, &model->rotation, 3);
    } else {
        value.x = value.y = value.z = 0;
    }
    if (overlay->track->channels & CHANNEL_SHORT_ANGLES) {
        Angles delta;
        ShortAngles *keys = overlay->track->rotations;
        interpolate_short_angles(&delta, short_angles_at(keys, overlay->first),
                                 short_angles_at(keys, overlay->second),
                                 overlay->weight);
        value.x += delta.x;
        value.y += delta.y;
        value.z += delta.z;
    }
    njRotateEx(&value, 0);
}
