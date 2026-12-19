#include "motion/sampling.h"
#include "motion/pose.h"
#include "motion/mesh.h"
#include "draw/matrix.h"

typedef void (*PoseRenderer)(Model *, PoseTrack **, char **, int);

void draw_angle_pose(Model *model, PoseTrack **tracks, char **data, int mode);
void draw_quaternion_pose(Model *model, PoseTrack **tracks, char **data,
                          int mode);
void draw_short_pose(Model *model, PoseTrack **tracks, char **data, int mode);

PoseRenderer pose_renderers[MOTION_FORMAT_COUNT] = {
    draw_angle_pose, draw_quaternion_pose, draw_short_pose};

int draw_pose(Model *model, PoseHeader *pose, int mode)
{
    PoseTrack *tracks;
    char *data;
#ifdef NONMATCHING
    int format = pose ? motion_format(pose->format) : MOTION_NO_FORMAT;
    if (format < 0 || (unsigned)mode >= MESH_MODE_COUNT) {
        return 0;
    }
    if (!model) {
        return 1;
    }
#else
    unsigned char index = pose->format;
    /* the mask changes no value of an unsigned char */
    int format = motion_formats[index & 0xff];
#endif
    tracks = (PoseTrack *)(pose + 1);
    data = (char *)(tracks + pose->count);
    begin_pose_draw(mode);
    pose_renderers[format](model, &tracks, &data, mode);
    end_pose_draw(mode);
    return 1;
}

void draw_angle_pose(Model *model, PoseTrack **tracks, char **data, int mode)
{
    while (model) {
        Vec3 *position;
        Angles *rotation;
        Vec3 *scale;
        position = (Vec3 *)*data;
        *data += sizeof(Vec3);
        rotation = (Angles *)*data;
        *data += sizeof(Angles);
        scale = (Vec3 *)*data;
        *data += sizeof(Vec3);
        njPushMatrixEx();
        if ((*tracks)->channels & CHANNEL_POSITION) {
            njTranslateEx(position);
        } else if (!(model->flags & MODEL_UNIT_POSITION)) {
            njTranslateEx(&model->position);
        }
        if ((*tracks)->channels & CHANNEL_ROTATION) {
            njRotateEx(rotation, 0);
        } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
            njRotateEx(&model->rotation, 0);
        }
        if ((*tracks)->channels & CHANNEL_SCALE) {
            njScaleEx(scale);
        } else if (!(model->flags & MODEL_UNIT_SCALE)) {
            njScaleEx(&model->scale);
        }
        if (model->mesh) {
            draw_pose_mesh(mode, model->mesh);
        }
        ++*tracks;
        if (model->child) {
            draw_angle_pose(model->child, tracks, data, mode);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}

void draw_quaternion_pose(Model *model, PoseTrack **tracks, char **data,
                          int mode)
{
    while (model) {
        Vec3 *position;
        Quaternion *rotation;
        Vec3 *scale;
        position = (Vec3 *)*data;
        *data += sizeof(Vec3);
        rotation = (Quaternion *)*data;
        *data += sizeof(Quaternion);
        scale = (Vec3 *)*data;
        *data += sizeof(Vec3);
        njPushMatrixEx();
        if ((*tracks)->channels & CHANNEL_POSITION) {
            njTranslateEx(position);
        } else if (!(model->flags & MODEL_UNIT_POSITION)) {
            njTranslateEx(&model->position);
        }
        if ((*tracks)->channels & CHANNEL_QUATERNION) {
            njQuaternionEx(rotation);
        } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
            njRotateEx(&model->rotation, 0);
        }
        if ((*tracks)->channels & CHANNEL_SCALE) {
            njScaleEx(scale);
        } else if (!(model->flags & MODEL_UNIT_SCALE)) {
            njScaleEx(&model->scale);
        }
        if (model->mesh) {
            draw_pose_mesh(mode, model->mesh);
        }
        ++*tracks;
        if (model->child) {
            draw_quaternion_pose(model->child, tracks, data, mode);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}

void draw_short_pose(Model *model, PoseTrack **tracks, char **data, int mode)
{
    while (model) {
        Vec3 *position;
        ShortAngles *rotation;
        Vec3 *scale;
        position = (Vec3 *)*data;
        *data += sizeof(Vec3);
        rotation = (ShortAngles *)*data;
        *data += sizeof(ShortAngles) + sizeof(short);
        scale = (Vec3 *)*data;
        *data += sizeof(Vec3);
        njPushMatrixEx();
        if ((*tracks)->channels & CHANNEL_POSITION) {
            njTranslateEx(position);
        } else if (!(model->flags & MODEL_UNIT_POSITION)) {
            njTranslateEx(&model->position);
        }
        if ((*tracks)->channels & CHANNEL_SHORT_ANGLES) {
            njRotateXYZ(0, rotation->x, rotation->y, rotation->z);
        } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
            njRotateEx(&model->rotation, 0);
        }
        if ((*tracks)->channels & CHANNEL_SCALE) {
            njScaleEx(scale);
        } else if (!(model->flags & MODEL_UNIT_SCALE)) {
            njScaleEx(&model->scale);
        }
        if (model->mesh) {
            draw_pose_mesh(mode, model->mesh);
        }
        ++*tracks;
        if (model->child) {
            draw_short_pose(model->child, tracks, data, mode);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}
