#include "stages/placements.h"
#include "stages/prop_callbacks.h"
#include "stages/bantam/swing.h"

void init_stage5_swing(Stage5Swing *, TaskPlacement *);

Task *create_stage5_swing(Task *parent, TaskPlacement *placement)
{
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    /* @bug with no shared ID free, the original creates the task under
     * ID -1 */
#ifdef NONMATCHING
    if (id < 0) {
        return 0;
    }
#endif
    return create_task_with_arg(parent, update_stage5_swing, draw_stage5_swing,
                                (TaskInit)init_stage5_swing,
                                destroy_stage5_swing, sizeof(Stage5Swing), id,
                                placement, 0);
}

void init_stage5_swing(Stage5Swing *prop, TaskPlacement *placement)
{
    int i;
    prop->state = TRIGGER_START;
    prop->flags = 0;
    i = placement->index;
    prop->placement = placement;
    prop->model = stage_object_models[i];
    prop->lod_model = stage_object_lod_models[i];
    prop->textures = stage_object_textures[i];
    prop->lod_textures = stage_object_lod_textures[i];
    prop->motion = placement->data.motion;
    prop->frame = 0;
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->scale.x = placement->scale.x;
    prop->scale.y = placement->scale.y;
    prop->scale.z = placement->scale.z;
    prop->body = create_body(16, 1, 0, stage_object_collision[i]);
    prop->sound = stage5_object_sound(i);
    prop->color.alpha = 0;
    prop->color.red = 0;
    prop->color.green = 0;
    prop->color.blue = 0;
}
