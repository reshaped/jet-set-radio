#include "motion/sampling.h"
#include "motion/layers.h"

LayerRenderer layer_renderers[MOTION_FORMAT_COUNT] = {
    draw_angle_layers, draw_angle_layers, draw_short_layers};

int draw_layered_motion(Model *model, Motion *base, float base_frame,
                        Motion *overlay, float overlay_frame, int mode)
{
    MotionState base_state, overlay_state;
#ifdef NONMATCHING
    int format = motion_sample_format(base, base_frame);
    if (format < 0 || (unsigned)mode >= MESH_MODE_COUNT ||
        motion_sample_format(overlay, overlay_frame) < 0) {
        return 0;
    }
#else
    int format = motion_formats[base->index];
#endif
    sample_motion(&base_state, base, base_frame);
    base_state.mode = mode;
    sample_motion(&overlay_state, overlay, overlay_frame);
    overlay_state.mode = mode;
    layer_renderers[format](model, &base_state, &overlay_state);
    return 1;
}

void draw_angle_layers(Model *model, MotionState *base, MotionState *overlay)
{
    while (model) {
        njPushMatrixEx();
        layer_position(model, base, overlay);
        layer_rotation(model, base, overlay);
        layer_scale(model, base, overlay);
        if (model->mesh) {
            mesh_renderers[base->mode](model->mesh);
        }
        ++base->track;
        ++overlay->track;
        if (model->child) {
            draw_angle_layers(model->child, base, overlay);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}

void draw_short_layers(Model *model, MotionState *base, MotionState *overlay)
{
    while (model) {
        njPushMatrixEx();
        layer_position(model, base, overlay);
        layer_short_rotation(model, base, overlay);
        layer_scale(model, base, overlay);
        if (model->mesh) {
            mesh_renderers[base->mode](model->mesh);
        }
        ++base->track;
        ++overlay->track;
        if (model->child) {
            draw_short_layers(model->child, base, overlay);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}
