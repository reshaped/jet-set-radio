#include "motion/vector.h"
#include "ninja_memory.h"
#include "motion/add.h"

void add_position(Model *model, Vec3 *out, MotionState *base,
                  MotionState *overlay)
{
    if (base->track->channels & CHANNEL_POSITION) {
        Vec3 *keys = base->track->positions;
        interpolate_vector(out, vec_at(keys, base->first),
                           vec_at(keys, base->second), base->weight);
    } else if (!(model->flags & MODEL_UNIT_POSITION)) {
        njMemCopy4(out, &model->position, 3);
    } else {
        out->x = out->y = out->z = 0;
    }
    if (overlay->track->channels & CHANNEL_POSITION) {
        Vec3 delta;
        Vec3 *keys = overlay->track->positions;
        interpolate_vector(&delta, vec_at(keys, overlay->first),
                           vec_at(keys, overlay->second), overlay->weight);
        njAddVector(out, &delta);
    }
}

void add_rotation(Model *model, Angles *out, MotionState *base,
                  MotionState *overlay)
{
    if (base->track->channels & CHANNEL_ROTATION) {
        Angles *keys = base->track->rotations;
        interpolate_angles(out, angles_at(keys, base->first),
                           angles_at(keys, base->second), base->weight);
    } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
        njMemCopy4(out, &model->rotation, 3);
    } else {
        out->x = out->y = out->z = 0;
    }
    if (overlay->track->channels & CHANNEL_ROTATION) {
        Angles delta;
        Angles *keys = overlay->track->rotations;
        interpolate_angles(&delta, angles_at(keys, overlay->first),
                           angles_at(keys, overlay->second), overlay->weight);
        out->x += delta.x;
        out->y += delta.y;
        out->z += delta.z;
    }
}

void add_scale(Model *model, Vec3 *out, MotionState *base, MotionState *overlay)
{
    if (base->track->channels & CHANNEL_SCALE) {
        Vec3 *keys = base->track->scales;
        interpolate_vector(out, vec_at(keys, base->first),
                           vec_at(keys, base->second), base->weight);
    } else if (!(model->flags & MODEL_UNIT_SCALE)) {
        njMemCopy4(out, &model->scale, 3);
    } else {
        out->x = out->y = out->z = 0;
    }
    if (overlay->track->channels & CHANNEL_SCALE) {
        Vec3 delta;
        Vec3 *keys = overlay->track->scales;
        interpolate_vector(&delta, vec_at(keys, overlay->first),
                           vec_at(keys, overlay->second), overlay->weight);
        njAddVector(out, &delta);
    }
}

void add_short_rotation(Model *model, Angles *out, MotionState *base,
                        MotionState *overlay)
{
    if (base->track->channels & CHANNEL_SHORT_ANGLES) {
        ShortAngles *keys = base->track->rotations;
        interpolate_short_angles(out, short_angles_at(keys, base->first),
                                 short_angles_at(keys, base->second),
                                 base->weight);
    } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
        njMemCopy4(out, &model->rotation, 3);
    } else {
        out->x = out->y = out->z = 0;
    }
    if (overlay->track->channels & CHANNEL_SHORT_ANGLES) {
        Angles delta;
        ShortAngles *keys = overlay->track->rotations;
        interpolate_short_angles(&delta, short_angles_at(keys, overlay->first),
                                 short_angles_at(keys, overlay->second),
                                 overlay->weight);
        out->x += delta.x;
        out->y += delta.y;
        out->z += delta.z;
    }
}
