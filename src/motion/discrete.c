#include "motion/discrete.h"
#include "motion/mesh.h"
#include "draw/matrix.h"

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
