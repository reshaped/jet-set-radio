/* the channels of a layered bake. each blends one joint's keys into *out. they
 * come from the overlay's track where it has the channel, and else from the
 * base's. with the channel in neither, *out is left alone, and model goes
 * unread */
#include "motion/bake.h"

void sample_position(Model *model, Vec3 *out, MotionState *base,
                     MotionState *overlay)
{
    if (overlay->track->channels & CHANNEL_POSITION) {
        Vec3 *keys = overlay->track->positions;
        interpolate_vector(out, vec_at(keys, overlay->first),
                           vec_at(keys, overlay->second), overlay->weight);
    } else if (base->track->channels & CHANNEL_POSITION) {
        Vec3 *keys = base->track->positions;
        interpolate_vector(out, vec_at(keys, base->first),
                           vec_at(keys, base->second), base->weight);
    }
}

void sample_rotation(Model *model, Angles *out, MotionState *base,
                     MotionState *overlay)
{
    if (overlay->track->channels & CHANNEL_ROTATION) {
        Angles *keys = overlay->track->rotations;
        interpolate_angles(out, angles_at(keys, overlay->first),
                           angles_at(keys, overlay->second), overlay->weight);
    } else if (base->track->channels & CHANNEL_ROTATION) {
        Angles *keys = base->track->rotations;
        interpolate_angles(out, angles_at(keys, base->first),
                           angles_at(keys, base->second), base->weight);
    }
}

void sample_scale(Model *model, Vec3 *out, MotionState *base,
                  MotionState *overlay)
{
    if (overlay->track->channels & CHANNEL_SCALE) {
        Vec3 *keys = overlay->track->scales;
        interpolate_vector(out, vec_at(keys, overlay->first),
                           vec_at(keys, overlay->second), overlay->weight);
    } else if (base->track->channels & CHANNEL_SCALE) {
        Vec3 *keys = base->track->scales;
        interpolate_vector(out, vec_at(keys, base->first),
                           vec_at(keys, base->second), base->weight);
    }
}

void sample_short_rotation(Model *model, Angles *out, MotionState *base,
                           MotionState *overlay)
{
    if (overlay->track->channels & CHANNEL_SHORT_ANGLES) {
        ShortAngles *keys = overlay->track->rotations;
        interpolate_short_angles(out, short_angles_at(keys, overlay->first),
                                 short_angles_at(keys, overlay->second),
                                 overlay->weight);
    } else if (base->track->channels & CHANNEL_SHORT_ANGLES) {
        ShortAngles *keys = base->track->rotations;
        interpolate_short_angles(out, short_angles_at(keys, base->first),
                                 short_angles_at(keys, base->second),
                                 base->weight);
    }
}
