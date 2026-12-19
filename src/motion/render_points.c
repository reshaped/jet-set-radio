#include "motion/walkers.h"
#include "motion/mesh.h"
#include "motion/sampling.h"
#include "motion/transform.h"

int motion_render_points(Model *model, Motion *motion, float frame, int mode,
                         JointPoints **targets)
{
    MotionState state;
    JointPoints *target;
    int joint;
#ifdef NONMATCHING
    int format = motion_sample_format(motion, frame);
    if (format < 0 || !targets || !*targets ||
        (unsigned)mode >= MESH_MODE_COUNT) {
        return 0;
    }
    if (!model) {
        return 1;
    }
#else
    int format = motion_formats[motion->index];
#endif
    sample_motion(&state, motion, frame);
    state.mode = mode;
    target = *targets;
    joint = 0;
    begin_pose_draw(mode);
    render_point_walkers[format](model, &state, &target, &joint);
    end_pose_draw(mode);
    return 1;
}

void render_points_rotation(Model *model, MotionState *state,
                            JointPoints **target, int *joint)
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
            draw_pose_mesh(state->mode, model->mesh);
        }
        if (*joint == (*target)->joint) {
            if ((*target)->count > 0) {
                njCalcPoints(0, (*target)->src, (*target)->dst,
                             (*target)->count);
            }
            ++*target;
        }
        ++state->track;
        ++*joint;
        if (model->child) {
            render_points_rotation(model->child, state, target, joint);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}

void render_points_short_rotation(Model *model, MotionState *state,
                                  JointPoints **target, int *joint)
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
            draw_pose_mesh(state->mode, model->mesh);
        }
        if (*joint == (*target)->joint) {
            if ((*target)->count > 0) {
                njCalcPoints(0, (*target)->src, (*target)->dst,
                             (*target)->count);
            }
            ++*target;
        }
        ++state->track;
        ++*joint;
        if (model->child) {
            render_points_short_rotation(model->child, state, target, joint);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}
