#include "motion/discrete.h"
#include "motion/mesh.h"
#include "draw/matrix.h"
#if defined(DREAMCAST) && SHINE_SCENERY
#include "motion/allocate.h"
#endif

#if defined(DREAMCAST) && SHINE_SCENERY
static inline void inline_frame_position(Model *model, Vec3 *keys, int frame,
                                         unsigned active)
{
    if (active) {
        njTranslateEx(vec_at(keys, frame));
    } else if (!(model->flags & MODEL_UNIT_POSITION)) {
        njTranslateEx(&model->position);
    }
}

static inline void inline_frame_scale(Model *model, Vec3 *keys, int frame,
                                      unsigned active)
{
    if (active) {
        njScaleEx(vec_at(keys, frame));
    } else if (!(model->flags & MODEL_UNIT_SCALE)) {
        njScaleEx(&model->scale);
    }
}

void draw_angle_frame(Model *model, MotionTrack **tracks, int frame, int mode)
{
    while (model) {
        Model *sibling = model->sibling;
        if (!njPushMatrixEx()) {
            unsigned skipped = 0;
            count_joints(model, &skipped);
            *tracks += skipped;
            return;
        }
        do {
            MotionTrack *track = *tracks;
            unsigned channels = track->channels;
            inline_frame_position(model, track->positions, frame,
                                  channels & CHANNEL_POSITION);
            if (channels & CHANNEL_ROTATION) {
                njRotateEx(angles_at(track->rotations, frame), 0);
            } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
                njRotateEx(&model->rotation, 0);
            }
            inline_frame_scale(model, track->scales, frame,
                               channels & CHANNEL_SCALE);
            if (model->mesh) {
                draw_joint_mesh(mode, model->mesh);
            }
            ++*tracks;
            model = model->child;
        } while (model && !model->sibling);
        if (model) {
            draw_angle_frame(model, tracks, frame, mode);
        }
        njPopMatrixEx();
        model = sibling;
    }
}

void draw_quaternion_frame(Model *model, MotionTrack **tracks, int frame,
                           int mode)
{
    while (model) {
        Model *sibling = model->sibling;
        if (!njPushMatrixEx()) {
            unsigned skipped = 0;
            count_joints(model, &skipped);
            *tracks += skipped;
            return;
        }
        do {
            MotionTrack *track = *tracks;
            unsigned channels = track->channels;
            inline_frame_position(model, track->positions, frame,
                                  channels & CHANNEL_POSITION);
            if (channels & CHANNEL_QUATERNION) {
                Quaternion *rotations = track->rotations;
                njQuaternionEx(&rotations[frame]);
            } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
                njRotateEx(&model->rotation, 0);
            }
            inline_frame_scale(model, track->scales, frame,
                               channels & CHANNEL_SCALE);
            if (model->mesh) {
                draw_joint_mesh(mode, model->mesh);
            }
            ++*tracks;
            model = model->child;
        } while (model && !model->sibling);
        if (model) {
            draw_quaternion_frame(model, tracks, frame, mode);
        }
        njPopMatrixEx();
        model = sibling;
    }
}

/* A lone child inherits the current matrix. Save the parent once for the
 * whole chain, and recurse only where siblings need the same parent. */
void draw_short_frame(Model *model, MotionTrack **tracks, int frame, int mode)
{
    while (model) {
        Model *sibling = model->sibling;
        if (!njPushMatrixEx()) {
            /* No sibling at this depth will fit. Keep the next track in
             * step with the caller's next sibling. */
            unsigned skipped = 0;
            count_joints(model, &skipped);
            *tracks += skipped;
            return;
        }
        do {
            MotionTrack *track = *tracks;
            unsigned channels = track->channels;
            inline_frame_position(model, track->positions, frame,
                                  channels & CHANNEL_POSITION);
            if (channels & CHANNEL_SHORT_ANGLES) {
                ShortAngles *key = short_angles_at(track->rotations, frame);
                njRotateXYZ(0, key->x, key->y, key->z);
            } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
                njRotateEx(&model->rotation, 0);
            }
            inline_frame_scale(model, track->scales, frame,
                               channels & CHANNEL_SCALE);
            if (model->mesh) {
                draw_joint_mesh(mode, model->mesh);
            }
            ++*tracks;
            model = model->child;
        } while (model && !model->sibling);
        if (model) {
            draw_short_frame(model, tracks, frame, mode);
        }
        njPopMatrixEx();
        model = sibling;
    }
}
#else
void draw_angle_frame(Model *model, MotionTrack **tracks, int frame, int mode)
{
    while (model) {
        Vec3 *position = (*tracks)->positions;
        Angles *rotation = (*tracks)->rotations;
        Vec3 *scale = (*tracks)->scales;
        unsigned channels = (*tracks)->channels;
        njPushMatrixEx();
        frame_position(model, position, frame, channels & CHANNEL_POSITION);
        frame_rotation(model, rotation, frame, channels & CHANNEL_ROTATION);
        frame_scale(model, scale, frame, channels & CHANNEL_SCALE);
        if (model->mesh) {
            draw_joint_mesh(mode, model->mesh);
        }
        ++*tracks;
        if (model->child) {
            draw_angle_frame(model->child, tracks, frame, mode);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}

void draw_quaternion_frame(Model *model, MotionTrack **tracks, int frame,
                           int mode)
{
    while (model) {
        Vec3 *position = (*tracks)->positions;
        Quaternion *rotation = (*tracks)->rotations;
        Vec3 *scale = (*tracks)->scales;
        njPushMatrixEx();
        frame_position(model, position, frame,
                       (*tracks)->channels & CHANNEL_POSITION);
        frame_quaternion(model, rotation, frame,
                         (*tracks)->channels & CHANNEL_QUATERNION);
        frame_scale(model, scale, frame, (*tracks)->channels & CHANNEL_SCALE);
        if (model->mesh) {
            draw_joint_mesh(mode, model->mesh);
        }
        ++*tracks;
        if (model->child) {
            draw_quaternion_frame(model->child, tracks, frame, mode);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}

void draw_short_frame(Model *model, MotionTrack **tracks, int frame, int mode)
{
    while (model) {
        Vec3 *position = (*tracks)->positions;
        ShortAngles *rotation = (*tracks)->rotations;
        Vec3 *scale = (*tracks)->scales;
        unsigned channels = (*tracks)->channels;
        njPushMatrixEx();
        if (channels & CHANNEL_POSITION) {
            njTranslateEx(vec_at(position, frame));
        } else if (!(model->flags & MODEL_UNIT_POSITION)) {
            njTranslateEx(&model->position);
        }
        if (channels & CHANNEL_SHORT_ANGLES) {
            ShortAngles *key = short_angles_at(rotation, frame);
            njRotateXYZ(0, key->x, key->y, key->z);
        } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
            njRotateEx(&model->rotation, 0);
        }
        if (channels & CHANNEL_SCALE) {
            njScaleEx(vec_at(scale, frame));
        } else if (!(model->flags & MODEL_UNIT_SCALE)) {
            njScaleEx(&model->scale);
        }
        if (model->mesh) {
            draw_joint_mesh(mode, model->mesh);
        }
        ++*tracks;
        if (model->child) {
            draw_short_frame(model->child, tracks, frame, mode);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}
#endif
