#include "motion/mix.h"

#ifdef __MWERKS__
#pragma optimize_for_size off
#endif

void write_short_mix(Model *model, MotionTrack **out, int frame,
                     MotionState *base, MotionState *other, float weight)
{
    Angles value;
    Vec3 *scale;

    if (!model) {
        return;
    }

    do {
        MotionTrack *dest = *out;
        MotionTrack *base_track = base->track;
        MotionTrack *other_track = other->track;
        Vec3 *position = dest->positions;
        ShortAngles *rotation = dest->rotations;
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

        if ((base->track->channels & CHANNEL_SHORT_ANGLES) ||
            (other->track->channels & CHANNEL_SHORT_ANGLES)) {
            ShortAngles *base_rotations = base_track->rotations;
            ShortAngles *other_rotations = other_track->rotations;
            mix_short_rotation(model, &value, base_rotations, base,
                               other_rotations, other, weight);
            rotation[frame].x = value.x;
            rotation[frame].y = value.y;
            rotation[frame].z = value.z;
            dest->channels |= CHANNEL_SHORT_ANGLES;
        } else {
            dest->channels &= ~CHANNEL_SHORT_ANGLES;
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
            write_short_mix(model->child, out, frame, base, other, weight);
        }
        model = model->sibling;
    } while (model);
}
