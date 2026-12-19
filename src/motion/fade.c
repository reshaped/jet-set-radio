#include "motion/sampling.h"
#include "motion/fade.h"
#include "motion/mesh.h"

FadeRenderer fade_renderers[MOTION_FORMAT_COUNT] = {
    draw_angle_fade, draw_quaternion_fade, draw_short_fade};

int draw_motion_fade(Model *model, Motion *base, Motion *other,
                     float base_frame, float other_frame, float weight,
                     int mode)
{
    MotionState base_state, other_state;
#ifdef NONMATCHING
    int format;
#else
    int format = motion_formats[base->index];
#endif
    if (weight == 0) {
        return draw_motion(model, base, base_frame, mode);
    }
    if (weight == 1) {
        return draw_motion(model, other, other_frame, mode);
    }
#ifdef NONMATCHING
    format = motion_sample_format(base, base_frame);
    if (format < 0 || (unsigned)mode >= MESH_MODE_COUNT ||
        motion_sample_format(other, other_frame) != format) {
        return 0;
    }
    if (!model) {
        return 1;
    }
#endif
    sample_motion(&base_state, base, base_frame);
    base_state.mode = mode;
    sample_motion(&other_state, other, other_frame);
    other_state.mode = mode;
    begin_pose_draw(mode);
    fade_renderers[format](model, &base_state, &other_state, weight);
    end_pose_draw(mode);
    return 1;
}

void draw_angle_fade(Model *model, MotionState *base, MotionState *other,
                     float weight)
{
    while (model) {
        Vec3 *base_positions = base->track->positions;
        Vec3 *other_positions = other->track->positions;
        Angles *base_rotations = base->track->rotations;
        Angles *other_rotations = other->track->rotations;
        Vec3 *base_scales = base->track->scales;
        Vec3 *other_scales = other->track->scales;
        njPushMatrixEx();
        fade_position(model, base_positions, base, other_positions, other,
                      weight);
        fade_rotation(model, base_rotations, base, other_rotations, other,
                      weight);
        fade_scale(model, base_scales, base, other_scales, other, weight);
        if (model->mesh) {
            draw_pose_mesh(base->mode, model->mesh);
        }
        ++base->track;
        ++other->track;
        if (model->child) {
            draw_angle_fade(model->child, base, other, weight);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}

void draw_quaternion_fade(Model *model, MotionState *base, MotionState *other,
                          float weight)
{
    while (model) {
        Vec3 *base_positions = base->track->positions;
        Vec3 *other_positions = other->track->positions;
        Quaternion *base_rotations = base->track->rotations;
        Quaternion *other_rotations = other->track->rotations;
        Vec3 *base_scales = base->track->scales;
        Vec3 *other_scales = other->track->scales;
        njPushMatrixEx();
        fade_position(model, base_positions, base, other_positions, other,
                      weight);
        fade_quaternion(model, base_rotations, base, other_rotations, other,
                        weight);
        fade_scale(model, base_scales, base, other_scales, other, weight);
        if (model->mesh) {
            draw_pose_mesh(base->mode, model->mesh);
        }
        ++base->track;
        ++other->track;
        if (model->child) {
            draw_quaternion_fade(model->child, base, other, weight);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}

void draw_short_fade(Model *model, MotionState *base, MotionState *other,
                     float weight)
{
    while (model) {
        Vec3 *base_positions = base->track->positions;
        Vec3 *other_positions = other->track->positions;
        ShortAngles *base_rotations = base->track->rotations;
        ShortAngles *other_rotations = other->track->rotations;
        Vec3 *base_scales = base->track->scales;
        Vec3 *other_scales = other->track->scales;
        njPushMatrixEx();
        fade_position(model, base_positions, base, other_positions, other,
                      weight);
        fade_short_rotation(model, base_rotations, base, other_rotations, other,
                            weight);
        fade_scale(model, base_scales, base, other_scales, other, weight);
        if (model->mesh) {
            draw_pose_mesh(base->mode, model->mesh);
        }
        ++base->track;
        ++other->track;
        if (model->child) {
            draw_short_fade(model->child, base, other, weight);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}
