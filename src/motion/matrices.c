#include "motion/walkers.h"
#include "motion/sampling.h"
#include "motion/transform.h"

int motion_matrices(Model *model, Motion *motion, float frame,
                    JointMatrix *targets)
{
    MotionState state;
    int joint;
    JointMatrix *target;
#ifdef NONMATCHING
    int format = motion_sample_format(motion, frame);
    if (format < 0 || !targets) {
        return 0;
    }
#else
    int format = motion_formats[motion->index];
#endif
    sample_motion(&state, motion, frame);
    target = targets;
    joint = 0;
    matrix_walkers[format](model, &state, &target, &joint);
    return 1;
}

void matrices_rotation(Model *model, MotionState *state, JointMatrix **target,
                       int *joint)
{
#ifdef NONMATCHING
    /* the port stops every call at the list's end. the original's return below
     * ends one call. the calls above it walk their remaining joints without
     * matching any */
    while (model && (*target)->joint != -1) {
#else
    while (model) {
#endif
        Vec3 *position = state->track->positions;
        Angles *rotation = state->track->rotations;
        Vec3 *scale = state->track->scales;
        njPushMatrixEx();
        transform_position(model, position, state);
        transform_rotation(model, rotation, state);
        transform_scale(model, scale, state);
        if (*joint == (*target)->joint) {
            njGetMatrix(MATRIX_ARG((*target)->matrix));
            ++*target;
            if ((*target)->joint == -1) {
                njPopMatrixEx();
                return;
            }
        }
        ++state->track;
        ++*joint;
        if (model->child) {
            matrices_rotation(model->child, state, target, joint);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}

void matrices_short_rotation(Model *model, MotionState *state,
                             JointMatrix **target, int *joint)
{
#ifdef NONMATCHING
    while (model && (*target)->joint != -1) {
#else
    while (model) {
#endif
        Vec3 *position = state->track->positions;
        ShortAngles *rotation = state->track->rotations;
        Vec3 *scale = state->track->scales;
        njPushMatrixEx();
        transform_position(model, position, state);
        transform_short_rotation(model, rotation, state);
        transform_scale(model, scale, state);
        if (*joint == (*target)->joint) {
            njGetMatrix(MATRIX_ARG((*target)->matrix));
            ++*target;
            if ((*target)->joint == -1) {
                njPopMatrixEx();
                return;
            }
        }
        ++state->track;
        ++*joint;
        if (model->child) {
            matrices_short_rotation(model->child, state, target, joint);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}
