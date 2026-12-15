#include "motion/layers.h"

void layer_position(Model *model, MotionState *base, MotionState *overlay)
{
    if (overlay->track->channels & CHANNEL_POSITION) {
        Vec3 value, *keys = overlay->track->positions;
        interpolate_vector(&value, vec_at(keys, overlay->first),
                           vec_at(keys, overlay->second), overlay->weight);
        njTranslateEx(&value);
    } else if (base->track->channels & CHANNEL_POSITION) {
        Vec3 value, *keys = base->track->positions;
        interpolate_vector(&value, vec_at(keys, base->first),
                           vec_at(keys, base->second), base->weight);
        njTranslateEx(&value);
    } else if (!(model->flags & MODEL_UNIT_POSITION)) {
        njTranslateEx(&model->position);
    }
}

void layer_rotation(Model *model, MotionState *base, MotionState *overlay)
{
    if (overlay->track->channels & CHANNEL_ROTATION) {
        Angles value, *keys = overlay->track->rotations;
        interpolate_angles(&value, angles_at(keys, overlay->first),
                           angles_at(keys, overlay->second), overlay->weight);
        njRotateEx(&value, 0);
    } else if (base->track->channels & CHANNEL_ROTATION) {
        Angles value, *keys = base->track->rotations;
        interpolate_angles(&value, angles_at(keys, base->first),
                           angles_at(keys, base->second), base->weight);
        njRotateEx(&value, 0);
    } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
        njRotateEx(&model->rotation, 0);
    }
}

void layer_scale(Model *model, MotionState *base, MotionState *overlay)
{
    if (overlay->track->channels & CHANNEL_SCALE) {
        Vec3 value, *keys = overlay->track->scales;
        interpolate_vector(&value, vec_at(keys, overlay->first),
                           vec_at(keys, overlay->second), overlay->weight);
        njScaleEx(&value);
    } else if (base->track->channels & CHANNEL_SCALE) {
        Vec3 value, *keys = base->track->scales;
        interpolate_vector(&value, vec_at(keys, base->first),
                           vec_at(keys, base->second), base->weight);
        njScaleEx(&value);
    } else if (!(model->flags & MODEL_UNIT_SCALE)) {
        njScaleEx(&model->scale);
    }
}

void layer_short_rotation(Model *model, MotionState *base, MotionState *overlay)
{
    if (overlay->track->channels & CHANNEL_SHORT_ANGLES) {
        Angles value;
        ShortAngles *keys = overlay->track->rotations;
        interpolate_short_angles(&value, short_angles_at(keys, overlay->first),
                                 short_angles_at(keys, overlay->second),
                                 overlay->weight);
        njRotateEx(&value, 0);
    } else if (base->track->channels & CHANNEL_SHORT_ANGLES) {
        Angles value;
        ShortAngles *keys = base->track->rotations;
        interpolate_short_angles(&value, short_angles_at(keys, base->first),
                                 short_angles_at(keys, base->second),
                                 base->weight);
        njRotateEx(&value, 0);
    } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
        njRotateEx(&model->rotation, 0);
    }
}
