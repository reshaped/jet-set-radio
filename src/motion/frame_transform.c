#include "motion/discrete.h"

void frame_position(Model *model, Vec3 *keys, int frame, int active)
{
    if (active) {
        njTranslateEx(vec_at(keys, frame));
    } else if (!(model->flags & MODEL_UNIT_POSITION)) {
        njTranslateEx(&model->position);
    }
}

void frame_rotation(Model *model, Angles *keys, int frame, int active)
{
    if (active) {
        njRotateEx(angles_at(keys, frame), 0);
    } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
        njRotateEx(&model->rotation, 0);
    }
}

void frame_scale(Model *model, Vec3 *keys, int frame, int active)
{
    if (active) {
        njScaleEx(vec_at(keys, frame));
    } else if (!(model->flags & MODEL_UNIT_SCALE)) {
        njScaleEx(&model->scale);
    }
}

void frame_quaternion(Model *model, Quaternion *keys, int frame, int active)
{
    if (active) {
        njQuaternionEx(&keys[frame]);
    } else if (!(model->flags & MODEL_UNIT_ROTATION)) {
        njRotateEx(&model->rotation, 0);
    }
}
