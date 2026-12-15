#include "motion/transform.h"
#include "motion/walkers.h"

void draw_depth_motion_angles(Model *model, MotionState *state, float depth)
{
    while (model) {
        Vec3 *position = state->track->positions;
        Angles *rotation = state->track->rotations;
        Vec3 *scale = state->track->scales;
        njPushMatrixEx();
        transform_position(model, position, state);
        transform_rotation(model, rotation, state);
        transform_scale(model, scale, state);
        if (model->mesh) {
            depth_mesh_renderers[state->mode](model->mesh, depth);
        }
        ++state->track;
        if (model->child) {
            draw_depth_motion_angles(model->child, state, depth);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}

void draw_depth_motion_quaternion(Model *model, MotionState *state, float depth)
{
    while (model) {
        Vec3 *position = state->track->positions;
        Quaternion *rotation = state->track->rotations;
        Vec3 *scale = state->track->scales;
        njPushMatrixEx();
        transform_position(model, position, state);
        transform_quaternion(model, rotation, state);
        transform_scale(model, scale, state);
        if (model->mesh) {
            depth_mesh_renderers[state->mode](model->mesh, depth);
        }
        ++state->track;
        if (model->child) {
            draw_depth_motion_quaternion(model->child, state, depth);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}

void draw_depth_motion_short_rotation(Model *model, MotionState *state,
                                      float depth)
{
    while (model) {
        Vec3 *position = state->track->positions;
        ShortAngles *rotation = state->track->rotations;
        Vec3 *scale = state->track->scales;
        njPushMatrixEx();
        transform_position(model, position, state);
        transform_short_rotation(model, rotation, state);
        transform_scale(model, scale, state);
        if (model->mesh) {
            depth_mesh_renderers[state->mode](model->mesh, depth);
        }
        ++state->track;
        if (model->child) {
            draw_depth_motion_short_rotation(model->child, state, depth);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}
