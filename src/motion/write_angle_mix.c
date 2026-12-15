#include "motion/mix.h"

#ifdef __MWERKS__
#pragma optimize_for_size off
#endif

void write_angle_mix(Model *model, MotionTrack **out, int frame,
                     MotionState *base, MotionState *other, float weight)
{
    Angles *rotation;
    Vec3 *scale;

    if (!model) {
        return;
    }

    do {
        MotionTrack *dest = *out;
        MotionTrack *base_track = base->track;
        MotionTrack *other_track = other->track;
        Vec3 *position = dest->positions;
        rotation = dest->rotations;
        scale = dest->scales;

        if ((base_track->channels & CHANNEL_POSITION) ||
            (other_track->channels & CHANNEL_POSITION)) {
            Vec3 *base_positions = base_track->positions;
            Vec3 *other_positions = other_track->positions;
            mix_position(model, &position[frame], base_positions, base,
                         other_positions, other, weight);
            dest->channels |= CHANNEL_POSITION;
        } else {
            dest->channels &= ~CHANNEL_POSITION;
        }

        if ((base->track->channels & CHANNEL_ROTATION) ||
            (other->track->channels & CHANNEL_ROTATION)) {
            Angles *base_rotations = base_track->rotations;
            Angles *other_rotations = other_track->rotations;
            mix_rotation(model, &rotation[frame], base_rotations, base,
                         other_rotations, other, weight);
            dest->channels |= CHANNEL_ROTATION;
        } else {
            dest->channels &= ~CHANNEL_ROTATION;
        }

        if ((base->track->channels & CHANNEL_SCALE) ||
            (other->track->channels & CHANNEL_SCALE)) {
            Vec3 *base_scales = base_track->scales;
            Vec3 *other_scales = other_track->scales;
            mix_scale(model, &scale[frame], base_scales, base, other_scales,
                      other, weight);
            dest->channels |= CHANNEL_SCALE;
        } else {
            dest->channels &= ~CHANNEL_SCALE;
        }

        ++*out;
        ++base->track;
        ++other->track;
        if (model->child) {
            write_angle_mix(model->child, out, frame, base, other, weight);
        }
        model = model->sibling;
    } while (model);
}
