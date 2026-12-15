#include "motion/mix.h"

#pragma opt_propagation off
void copy_quaternions(Model *model, MotionTrack **out, int frame,
                      MotionTrack **src, int index)
{
    while (model) {
        MotionTrack *dest = *out;
        MotionTrack *source = *src;
#ifndef NONMATCHING
        Vec3 *new_position = dest->positions;
        Vec3 *position = source->positions;
        Quaternion *new_rotation = dest->rotations;
        Quaternion *rotation = source->rotations;
        Vec3 *new_scale = dest->scales;
        Vec3 *scale = source->scales;
        unsigned dest_offset = ((frame << 1) + (unsigned)frame) * sizeof(float);

        new_rotation += frame;
        new_position = (Vec3 *)((char *)new_position + dest_offset);
        position = vec_at(position, index);
        scale = vec_at(scale, index);
        new_scale = (Vec3 *)((char *)new_scale + dest_offset);
        rotation += index;
#endif

        if (source->channels & CHANNEL_POSITION) {
            dest->channels |= CHANNEL_POSITION;
#ifdef NONMATCHING
            dest->positions[frame] = source->positions[index];
#else
            *new_position = *position;
#endif
        } else {
            dest->channels &= ~CHANNEL_POSITION;
        }
        if (source->channels & CHANNEL_QUATERNION) {
#ifdef NONMATCHING
            dest->channels =
                (dest->channels & ~(CHANNEL_ROTATION | CHANNEL_SHORT_ANGLES)) |
                CHANNEL_QUATERNION;
            ((Quaternion *)dest->rotations)[frame] =
                ((Quaternion *)source->rotations)[index];
#else
            dest->channels |= CHANNEL_QUATERNION;
            *new_rotation = *rotation;
#endif
        } else {
            dest->channels &= ~CHANNEL_QUATERNION;
        }
        if (source->channels & CHANNEL_SCALE) {
            dest->channels |= CHANNEL_SCALE;
#ifdef NONMATCHING
            dest->scales[frame] = source->scales[index];
#else
            *new_scale = *scale;
#endif
        } else {
            dest->channels &= ~CHANNEL_SCALE;
        }

        ++*out;
        ++*src;
        /* @bug the original hands each child to copy_angles, which copies
         * no quaternion. below model's level, quaternion keys stay as they
         * were, and so does each track's CHANNEL_QUATERNION bit */
        if (model->child) {
#ifdef NONMATCHING
            copy_quaternions(model->child, out, frame, src, index);
#else
            copy_angles(model->child, out, frame, src, index);
#endif
        }
        model = model->sibling;
    }
}
