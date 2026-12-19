#if defined(DREAMCAST) && SHINE_SCENERY
#include "motion/mesh.h"
#include "motion/motion.h"
#include "stages/draw.h"
#include "props.h"

void draw_prop_child(Model *model)
{
    if (!model || !model->child || !model->child->mesh) {
        return;
    }
    njCnkEasyDrawModel(model->child->mesh);
}

void draw_prop_base(Model *model)
{
    Model *sibling = model && model->child ? model->child->sibling : NULL;
    if (sibling) {
        draw_stage_object(sibling);
    }
    njControl3D(0);
    if (model && model->mesh) {
        njCnkEasyDrawModel(model->mesh);
    }
}

int port_easy_motion_model(void *raw)
{
    return _njCnkEasyDrawModel((Mesh *)raw);
}

void port_easy_motion(Model *model, KeyMotion *motion, float frame)
{
    njCnkEasyDrawMotion(model, motion, frame);
}
#endif
