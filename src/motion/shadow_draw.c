#include "motion/sampling.h"
#include "motion/key_draw.h"

/* njPrintC as ninja.h declares it, and NJM_LOCATION as ninja.h defines it */
void njPrintC(int location, const char *text);
#define NJM_LOCATION(x, y) ((x) << 16 | (y))

void jtCnkShadowDrawMotion(Model *model, KeyMotion *motion, float frame)
{
    KeyState state;
    int format;
    unsigned first, second;

#ifdef NONMATCHING
    if (!motion || !motion->tracks || !finite_float(frame) || frame < 0 ||
        frame >= motion->frames ||
        (motion->interpolation & KEY_UNSUPPORTED_INTERPOLATION)) {
        return;
    }
#endif
    if (motion->channels < KEY_CHANNEL_COUNT) {
        format = shadow_formats[motion->channels];
    } else {
        njPrintC(NJM_LOCATION(10, 10),
                 "jtCnkShadowDrawMotion:Not Support Motion Type!!");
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
    shadow_renderers[format](model, &state);
}

void draw_shadow_object(Model *model)
{
    while (model) {
        njPushMatrixEx();
        njTranslateEx(&model->position);
        njRotateEx(&model->rotation, 0);
        njScaleEx(&model->scale);
        if (model->mesh) {
            draw_extruded_shadow(model->mesh);
        }
        if (model->child) {
            draw_shadow_object(model->child);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}

void draw_shadow_positions(Model *model, KeyState *state)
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
            draw_extruded_shadow(model->mesh);
        }
        state->track = (PositionTrack *)state->track + 1;
        if (model->child) {
            draw_shadow_positions(model->child, state);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}

void draw_shadow_rotations(Model *model, KeyState *state)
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
            draw_extruded_shadow(model->mesh);
        }
        state->track = (RotationTrack *)state->track + 1;
        if (model->child) {
            draw_shadow_rotations(model->child, state);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}

void draw_shadow_scales(Model *model, KeyState *state)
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
            draw_extruded_shadow(model->mesh);
        }
        state->track = (ScaleTrack *)state->track + 1;
        if (model->child) {
            draw_shadow_scales(model->child, state);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}
