#include "motion/walkers.h"
#include "motion/sampling.h"
#include "motion/transform.h"

int motion_points(Model *model, Motion *motion, float frame,
                  JointPoints **targets)
{
    MotionState state;
    JointPoints *target;
    int joint;
#ifdef NONMATCHING
    int format = motion_sample_format(motion, frame);
    if (format < 0 || !targets || !*targets) {
        return 0;
    }
#else
    int format = motion_formats[motion->index];
#endif
    sample_motion(&state, motion, frame);
    target = *targets;
    joint = 0;
    point_walkers[format](model, &state, &target, &joint);
    return 1;
}

void points_rotation(Model *model, MotionState *state, JointPoints **target,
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
            if ((*target)->count > 0) {
                njCalcPoints(0, (*target)->src, (*target)->dst,
                             (*target)->count);
            }
            ++*target;
            if ((*target)->joint == -1) {
                njPopMatrixEx();
                return;
            }
        }
        ++state->track;
        ++*joint;
        if (model->child) {
            points_rotation(model->child, state, target, joint);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}

void points_short_rotation(Model *model, MotionState *state,
                           JointPoints **target, int *joint)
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
            if ((*target)->count > 0) {
                njCalcPoints(0, (*target)->src, (*target)->dst,
                             (*target)->count);
            }
            ++*target;
            if ((*target)->joint == -1) {
                njPopMatrixEx();
                return;
            }
        }
        ++state->track;
        ++*joint;
        if (model->child) {
            points_short_rotation(model->child, state, target, joint);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}
