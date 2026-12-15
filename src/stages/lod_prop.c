/* the task's draw switches to lod_model past stage6_lod_distance_3 from
 * the camera. the draw command its update queues takes the near model at
 * any distance */
#include "timing.h"
#include "stages/draw56.h"
#include "stages/view.h"
#include "stages/lod_prop.h"
#include "stages/prop_callbacks.h"

/* a squared distance from the stage reference. the draw command reaches
 * 500 units */
#define DRAW_DISTANCE_SQ 250000.0F

/* the depth past which the task's draw culls the model's nodes */
#define DRAW_DEPTH 500.0F

void init_lod_prop(Task *task, void *arg)
{
    LodProp *prop = (LodProp *)task;
    TaskPlacement *placement = arg;
    int i;
    prop->state = SCENERY_INIT;
    prop->flags = 0;
    i = placement->index;
    prop->placement = placement;
    prop->model = stage_object_models[i];
    prop->lod_model = stage_object_lod_models[i];
    prop->textures = stage_object_textures[i];
    prop->lod_textures = stage_object_lod_textures[i];
    prop->frame = 0;
    if (placement->flags & PLACEMENT_MOTION) {
        prop->motion = placement->data.motion;
    } else {
        prop->motion = 0;
    }
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->scale.x = placement->scale.x;
    prop->scale.y = placement->scale.y;
    prop->scale.z = placement->scale.z;
}

void update_lod_prop(Task *task)
{
    LodProp *prop = (LodProp *)task;
    switch (prop->state) {
    case SCENERY_INIT:
        prop->state = SCENERY_ACTIVE;
        break;
    case SCENERY_ACTIVE:
        if (prop->motion) {
            prop->frame += MOTION_STEP;
            if (prop->frame > prop->motion->frames + (-MOTION_STEP)) {
                prop->frame = 0;
            }
        }
        break;
    case SCENERY_REMOVE:
        delete_task(task);
        break;
    }
    njPushMatrixEx();
    njTranslateEx(&prop->position);
    njRotateEx(&prop->rotation, 0);
    njScaleEx(&prop->scale);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    if (stage_reference_distance_sq(&prop->position) < DRAW_DISTANCE_SQ) {
        queue_prop_draw(task, prop->textures, prop->model, prop->motion,
                        prop->frame);
    }
    njPopMatrixEx();
}

static inline void draw_lod_prop(LodProp *prop)
{
    Model *model;
    TextureList *textures;
    if (in_range_c(prop->position.x, prop->position.z)) {
        njControl3D(NJD_CONTROL_3D_SHADOW);
        model = prop->model;
        textures = prop->textures;
        if (camera_distance_squared(&prop->position) >=
            stage6_lod_distance_3 * stage6_lod_distance_3) {
            model = prop->lod_model;
            textures = prop->lod_textures;
        }
        njSetTexture(textures);
        if (prop->motion) {
            if (prop->flags & SCENERY_SIMPLE) {
                draw_motion(model, prop->motion, prop->frame, MESH_SIMPLE);
            } else {
                draw_motion(model, prop->motion, prop->frame, MESH_EASY);
            }
        } else {
            if (prop->flags & SCENERY_SIMPLE) {
                draw_visible_tree_simple(model, DRAW_DEPTH);
            } else {
                draw_visible_tree_easy(model, DRAW_DEPTH);
            }
        }
    }
}

void draw_lod_prop_task(Task *task)
{
    draw_lod_prop((LodProp *)task);
}

void destroy_lod_prop(Task *task)
{
    LodProp *prop = (LodProp *)task;
    release_task_id(task->id);
    prop->placement->task = 0;
}
