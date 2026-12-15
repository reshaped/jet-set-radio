#include "stages/motion_prop.h"
#include "motion/uv.h"
#include "menu/menu_render.h"
#include "stages/benten/district.h"
#include "stages/prop_callbacks.h"

#define QUEUE_DISTANCE_SQ 2500.0F

void init_stage3_uv_prop(Task *task, void *arg)
{
    Stage3UvProp *prop = (Stage3UvProp *)task;
    Stage3Placement *p = arg;
    int index;

    prop->state = SCENERY_INIT;
    index = p->index;
    prop->placement = p;
    prop->model = stage3_group5_models[index];
    prop->textures = stage3_group5_textures[index];
    prop->uv = stage3_group5_uv[index];
    prop->position = p->position;
    prop->rotation.x = p->rotation.x;
    prop->rotation.y = p->rotation.y;
    prop->rotation.z = p->rotation.z;
    prop->scale.x = p->scale.x;
    prop->scale.y = p->scale.y;
    prop->scale.z = p->scale.z;
}

void update_stage3_uv_prop(Task *task)
{
    Stage3UvProp *prop = (Stage3UvProp *)task;
    switch (prop->state) {
    case SCENERY_INIT:
        prop->state = SCENERY_ACTIVE;
        break;
    case SCENERY_ACTIVE:
        break;
    case SCENERY_REMOVE:
        delete_task(task);
#ifdef NONMATCHING
        return;
#else
        break;
#endif
    }
    njPushMatrixEx();
    njTranslateEx(&prop->position);
    njRotateEx(&prop->rotation, 0);
    njScaleEx(&prop->scale);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    if (camera_distance_squared(&prop->position) < QUEUE_DISTANCE_SQ) {
        queue_prop_draw(task, prop->textures, prop->model, 0, 0);
    }
    njPopMatrixEx();
}

void draw_stage3_uv_prop(Task *task)
{
    Stage3UvProp *prop = (Stage3UvProp *)task;
    if (in_range_a(prop->position.x, prop->position.z)) {
        njCnkSetEasyLight(0, 0, 1);
        njCnkSetEasyLightColor(1, 1, 1);
        njCnkSetEasyLightIntensity(1, 0.5F);
        if (prop->uv) {
            update_uv_animation(prop->model, prop->uv);
        }
        njControl3D(NJD_CONTROL_3D_SHADOW);
        njSetTexture(prop->textures);
        njCnkEasyDrawObject(prop->model);
    }
}

void destroy_stage3_uv_prop(Task *task)
{
    Stage3UvProp *prop = (Stage3UvProp *)task;
    release_task_id(task->id);
#ifdef NONMATCHING
    /* a placement respawned before this destructor runs keeps its new prop */
    if (prop->placement->task == task) {
        prop->placement->task = 0;
    }
#else
    prop->placement->task = 0;
#endif
}
