#include "stages/models.h"
#include "stages/placements.h"
#include "stages/benten/loop.h"

Task *create_stage3_loop_prop(Task *parent, Stage3Placement *placement)
{
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    if (id < 0) {
        return 0;
    }
    return create_task_with_arg(
        parent, update_stage3_loop_prop, draw_stage3_loop_prop,
        (TaskInit)init_stage3_loop_prop, destroy_stage3_loop_prop,
        sizeof(Stage3LoopProp), id, placement, 0);
}

void init_stage3_loop_prop(Stage3LoopProp *prop, Stage3Placement *placement)
{
    int index;

    prop->state = LOOP_PROP_INIT;
    prop->flags = 0;
    index = placement->index;
    prop->placement = placement;
    prop->model = stage3_group3_models[index];
    prop->textures = stage3_group3_textures[index];
    prop->motion = placement->data.motion;
    prop->frame = 0;
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->scale.x = placement->scale.x;
    prop->scale.y = placement->scale.y;
    prop->scale.z = placement->scale.z;
    prop->collision = create_collision_group(stage3_group3_collision[index]);
    prop->body = create_body(
        8, 1, 0,
        (CollisionModel *)(STAGE_BUFFER_ADDRESS + STAGE3_OFFSET(0x279478)));
}
