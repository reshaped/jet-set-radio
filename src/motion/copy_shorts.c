#include "ninja_memory.h"
#include "motion/mix.h"

void copy_short_angles(Model *model, MotionTrack **out, int frame,
                       MotionTrack **src, int index)
{
    while (model) {
        MotionTrack *dest = *out;
        MotionTrack *source = *src;
        if (source->channels & CHANNEL_POSITION) {
            Vec3 *new_position = vec_at(dest->positions, frame);
            Vec3 *position = vec_at(source->positions, index);
            dest->channels |= CHANNEL_POSITION;
            njMemCopy4(new_position, position, 3);
        } else {
            dest->channels &= ~CHANNEL_POSITION;
        }
        if (source->channels & CHANNEL_SHORT_ANGLES) {
            ShortAngles *new_rotation = short_angles_at(dest->rotations, frame);
            ShortAngles *rotation = short_angles_at(source->rotations, index);
            dest->channels |= CHANNEL_SHORT_ANGLES;
            njMemCopy(new_rotation, rotation, sizeof(ShortAngles));
        } else {
            dest->channels &= ~CHANNEL_SHORT_ANGLES;
        }
        if (source->channels & CHANNEL_SCALE) {
            Vec3 *new_scale = vec_at(dest->scales, frame);
            Vec3 *scale = vec_at(source->scales, index);
            dest->channels |= CHANNEL_SCALE;
            njMemCopy4(new_scale, scale, 3);
        } else {
            dest->channels &= ~CHANNEL_SCALE;
        }
        ++*out;
        ++*src;
        if (model->child) {
            copy_short_angles(model->child, out, frame, src, index);
        }
        model = model->sibling;
    }
}
