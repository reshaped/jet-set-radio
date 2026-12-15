#include "motion/add.h"

LayerRenderer additive_renderers[MOTION_FORMAT_COUNT] = {
    draw_angle_additive, draw_angle_additive, draw_short_additive};

void draw_angle_additive(Model *model, MotionState *base, MotionState *overlay)
{
    while (model) {
        njPushMatrixEx();
        apply_additive_position(model, base, overlay);
        apply_additive_rotation(model, base, overlay);
        apply_additive_scale(model, base, overlay);
        if (model->mesh) {
            mesh_renderers[base->mode](model->mesh);
        }
        ++base->track;
        ++overlay->track;
        if (model->child) {
            draw_angle_additive(model->child, base, overlay);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}

void draw_short_additive(Model *model, MotionState *base, MotionState *overlay)
{
    while (model) {
        njPushMatrixEx();
        apply_additive_position(model, base, overlay);
        apply_additive_short_rotation(model, base, overlay);
        apply_additive_scale(model, base, overlay);
        if (model->mesh) {
            mesh_renderers[base->mode](model->mesh);
        }
        ++base->track;
        ++overlay->track;
        if (model->child) {
            draw_short_additive(model->child, base, overlay);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}
