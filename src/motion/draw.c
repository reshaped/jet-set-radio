#include "motion/walkers.h"
#include "motion/sampling.h"
#include "motion/mesh.h"
#ifdef NONMATCHING
#include "motion/discrete.h"
#endif
#if defined(DREAMCAST) && SHINE_SCENERY
#include "motion/allocate.h"
#include "motion/transform.h"
#endif

int draw_motion(Model *model, Motion *motion, float frame, int mode)
{
    MotionState state;
#ifdef NONMATCHING
    int format = motion_sample_format(motion, frame);
    if (format < 0 || (unsigned)mode >= MESH_MODE_COUNT) {
        return 0;
    }
    if (!model) {
        return 1;
    }
    /* motion_sample_format kept frame at least 0 and below motion->frames,
     * at most 65535, so the cast can't overflow. a whole frame, such as a
     * baked pose's 0, draws its one key through draw_motion_frame */
    int first = (int)frame;
    if (frame == first) {
        return draw_motion_frame(model, motion, first, mode);
    }
    unsigned second = first + 1;
#else
    int format = motion_formats[motion->index];
    unsigned first = floorf(frame);
    unsigned second = ceil(frame);
#endif
    if (second >= motion->frames) {
        second = 0;
    }
    state.track = motion->tracks;
    state.first = first;
    state.second = second;
    state.weight = frame - first;
    state.mode = mode;
    begin_joint_draw(mode);
    motion_renderers[format](model, &state);
    end_joint_draw(mode);
    return 1;
}

#if defined(DREAMCAST) && SHINE_SCENERY
void draw_motion_angles(Model *model, MotionState *state)
{
    while (model) {
        Model *sibling = model->sibling;
        if (!njPushMatrixEx()) {
            unsigned skipped = 0;
            count_joints(model, &skipped);
            state->track += skipped;
            return;
        }
        do {
            Vec3 *position = state->track->positions;
            Angles *rotation = state->track->rotations;
            Vec3 *scale = state->track->scales;
            transform_position(model, position, state);
            transform_rotation(model, rotation, state);
            transform_scale(model, scale, state);
            if (model->mesh) {
                draw_joint_mesh(state->mode, model->mesh);
            }
            ++state->track;
            model = model->child;
        } while (model && !model->sibling);
        if (model) {
            draw_motion_angles(model, state);
        }
        njPopMatrixEx();
        model = sibling;
    }
}

void draw_motion_quaternion(Model *model, MotionState *state)
{
    while (model) {
        Model *sibling = model->sibling;
        if (!njPushMatrixEx()) {
            unsigned skipped = 0;
            count_joints(model, &skipped);
            state->track += skipped;
            return;
        }
        do {
            Vec3 *position = state->track->positions;
            Quaternion *rotation = state->track->rotations;
            Vec3 *scale = state->track->scales;
            transform_position(model, position, state);
            transform_quaternion(model, rotation, state);
            transform_scale(model, scale, state);
            if (model->mesh) {
                draw_joint_mesh(state->mode, model->mesh);
            }
            ++state->track;
            model = model->child;
        } while (model && !model->sibling);
        if (model) {
            draw_motion_quaternion(model, state);
        }
        njPopMatrixEx();
        model = sibling;
    }
}

void draw_motion_short_rotation(Model *model, MotionState *state)
{
    while (model) {
        Model *sibling = model->sibling;
        if (!njPushMatrixEx()) {
            unsigned skipped = 0;
            count_joints(model, &skipped);
            state->track += skipped;
            return;
        }
        do {
            Vec3 *position = state->track->positions;
            ShortAngles *rotation = state->track->rotations;
            Vec3 *scale = state->track->scales;
            transform_position(model, position, state);
            transform_short_rotation(model, rotation, state);
            transform_scale(model, scale, state);
            if (model->mesh) {
                draw_joint_mesh(state->mode, model->mesh);
            }
            ++state->track;
            model = model->child;
        } while (model && !model->sibling);
        if (model) {
            draw_motion_short_rotation(model, state);
        }
        njPopMatrixEx();
        model = sibling;
    }
}
#else
void draw_motion_angles(Model *model, MotionState *state)
{
    while (model) {
        Vec3 *position = state->track->positions;
        Angles *rotation = state->track->rotations;
        Vec3 *scale = state->track->scales;
        njPushMatrixEx();
        apply_position(model, position, state);
        apply_rotation(model, rotation, state);
        apply_scale(model, scale, state);
        if (model->mesh) {
            draw_joint_mesh(state->mode, model->mesh);
        }
        ++state->track;
        if (model->child) {
            draw_motion_angles(model->child, state);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}

void draw_motion_quaternion(Model *model, MotionState *state)
{
    while (model) {
        Vec3 *position = state->track->positions;
        Quaternion *rotation = state->track->rotations;
        Vec3 *scale = state->track->scales;
        njPushMatrixEx();
        apply_position(model, position, state);
        apply_quaternion(model, rotation, state);
        apply_scale(model, scale, state);
        if (model->mesh) {
            draw_joint_mesh(state->mode, model->mesh);
        }
        ++state->track;
        if (model->child) {
            draw_motion_quaternion(model->child, state);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}

void draw_motion_short_rotation(Model *model, MotionState *state)
{
    while (model) {
        Vec3 *position = state->track->positions;
        ShortAngles *rotation = state->track->rotations;
        Vec3 *scale = state->track->scales;
        njPushMatrixEx();
        apply_position(model, position, state);
        apply_short_rotation(model, rotation, state);
        apply_scale(model, scale, state);
        if (model->mesh) {
            draw_joint_mesh(state->mode, model->mesh);
        }
        ++state->track;
        if (model->child) {
            draw_motion_short_rotation(model->child, state);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}
#endif
