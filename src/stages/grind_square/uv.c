#include "stages/view.h"
#include "stages/grind_square/uv.h"
#include "stages/prop_callbacks.h"

/* the prop queues its draw for replay within 250 units of the stage
 * reference */
#define QUEUE_DISTANCE_SQ 62500

/* draw_stage6_object culls each mesh whose center lies deeper than this in
 * view */
#define DEPTH_LIMIT 500

void init_stage6_object(Task *task, void *arg)
{
    Stage6Object *prop = (Stage6Object *)task;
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
    prop->scroll = placement->data.scroll;
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->scale.x = placement->scale.x;
    prop->scale.y = placement->scale.y;
    prop->scale.z = placement->scale.z;
}

#define PROP(task) ((Stage6Object *)(task))

#pragma opt_common_subs off
void update_stage6_object(Task *task)
{
    switch (PROP(task)->state) {
    case SCENERY_INIT:
        PROP(task)->state = SCENERY_ACTIVE;
        break;
    case SCENERY_ACTIVE:
        break;
    case SCENERY_REMOVE:
        delete_task(task);
        break;
    }
    njPushMatrixEx();
    njTranslateEx(&PROP(task)->position);
    njRotateEx(&PROP(task)->rotation, 0);
    njScaleEx(&PROP(task)->scale);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    if (stage_reference_distance_sq(&PROP(task)->position) <
        QUEUE_DISTANCE_SQ) {
        queue_prop_draw(task, PROP(task)->textures, PROP(task)->model, 0, 0);
    }
    njPopMatrixEx();
}

#pragma opt_common_subs reset
void draw_stage6_object(Task *task)
{
    Model *model;
    if ((PROP(task)->flags & SCENERY_ALWAYS_DRAW) ||
        stage_in_range(PROP(task)->position.x, PROP(task)->position.z)) {
        njControl3D(NJD_CONTROL_3D_SHADOW);
        update_uv_animation(PROP(task)->model, PROP(task)->scroll);
        model = PROP(task)->model;
        njSetTexture(PROP(task)->textures);
        if (PROP(task)->flags & SCENERY_SIMPLE) {
            draw_visible_tree_simple(model, DEPTH_LIMIT);
        } else {
            draw_visible_tree_easy(model, DEPTH_LIMIT);
        }
    }
}

void destroy_stage6_object(Task *task)
{
    release_task_id(task->id);
    PROP(task)->placement->task = 0;
}
