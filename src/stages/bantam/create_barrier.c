#include "stages/placements.h"
#include "stages/prop_callbacks.h"
#include "stages/bantam/gate.h"

void init_stage5_barrier(Stage5Barrier *, TaskPlacement *);

Task *create_stage5_barrier(Task *parent, TaskPlacement *placement)
{
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    /* @bug with no shared ID free, the original creates the task under
     * ID -1 */
#ifdef NONMATCHING
    if (id < 0) {
        return 0;
    }
#endif
    return create_task_with_arg(
        parent, update_stage5_barrier, draw_stage5_barrier,
        (TaskInit)init_stage5_barrier, destroy_stage5_barrier,
        sizeof(Stage5Barrier), id, placement, TASK_WHEN_BUSY);
}

void init_stage5_barrier(Stage5Barrier *prop, TaskPlacement *placement)
{
    int i;
    prop->state = TRIGGER_START;
    i = placement->index;
    prop->placement = placement;
    prop->model = stage_object_models[i];
    prop->lod_model = stage_object_lod_models[i];
    prop->textures = stage_object_textures[i];
    prop->lod_textures = stage_object_lod_textures[i];
    prop->motion = placement->data.motion;
    prop->frame = 0;
    prop->timer = 0;
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->scale.x = placement->scale.x;
    prop->scale.y = placement->scale.y;
    prop->scale.z = placement->scale.z;
    prop->body = create_body(16, 1, 0, stage_object_collision[i]);
    prop->sound = stage5_object_sound(i);
}
