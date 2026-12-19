#include "motion/sampling.h"
#include "motion/key_draw.h"

void draw_key_motion(Model *model, KeyMotion *motion, float frame)
{
    KeyState state;
    int format;
    unsigned first, second;

#ifdef NONMATCHING
    if (!model || !motion || !motion->tracks || !finite_float(frame) ||
        frame < 0 || frame >= motion->frames ||
        (motion->interpolation & KEY_UNSUPPORTED_INTERPOLATION)) {
        return;
    }
#endif
    if (motion->channels < KEY_CHANNEL_COUNT) {
        format = key_formats[motion->channels];
    } else {
        return;
    }
    first = floorf(frame);
    second = first + 1;
    if (second >= motion->frames) {
        second = 0;
    }
    state.track = motion->tracks;
    state.first = first;
    state.second = second;
    state.weight = frame - first;
    state.mode = (motion->interpolation & KEY_INTERPOLATION_MASK) >>
                 KEY_INTERPOLATION_SHIFT;
    begin_pose_draw(MESH_TOON);
    key_renderers[format](model, &state);
    end_pose_draw(MESH_TOON);
}

void draw_key_positions(Model *model, KeyState *state)
{
    while (model) {
        PositionTrack *track = state->track;
        VectorKey *position = track->positions;
        njPushMatrixEx();
        position_samplers[state->mode](model, position, state,
                                       track->position_count);
        if (!(model->flags & MODEL_UNIT_ROTATION)) {
            njRotateEx(&model->rotation, 0);
        }
        if (!(model->flags & MODEL_UNIT_SCALE)) {
            njScaleEx(&model->scale);
        }
        if (model->mesh) {
            draw_key_mesh(model->mesh);
        }
        state->track = (PositionTrack *)state->track + 1;
        if (model->child) {
            draw_key_positions(model->child, state);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}

void draw_key_rotations(Model *model, KeyState *state)
{
    while (model) {
        RotationTrack *track = state->track;
        VectorKey *position = track->positions;
        RotationKey *rotation = track->rotations;
        njPushMatrixEx();
        position_samplers[state->mode](model, position, state,
                                       track->position_count);
        rotation_samplers[state->mode](model, rotation, state,
                                       track->rotation_count);
        if (!(model->flags & MODEL_UNIT_SCALE)) {
            njScaleEx(&model->scale);
        }
        if (model->mesh) {
            draw_key_mesh(model->mesh);
        }
        state->track = (RotationTrack *)state->track + 1;
        if (model->child) {
            draw_key_rotations(model->child, state);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}

void draw_key_scales(Model *model, KeyState *state)
{
    while (model) {
        ScaleTrack *track = state->track;
        VectorKey *position = track->positions;
        RotationKey *rotation = track->rotations;
        VectorKey *scale = track->scales;
        njPushMatrixEx();
        position_samplers[state->mode](model, position, state,
                                       track->position_count);
        rotation_samplers[state->mode](model, rotation, state,
                                       track->rotation_count);
        scale_samplers[state->mode](model, scale, state, track->scale_count);
        if (model->mesh) {
            draw_key_mesh(model->mesh);
        }
        state->track = (ScaleTrack *)state->track + 1;
        if (model->child) {
            draw_key_scales(model->child, state);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}
