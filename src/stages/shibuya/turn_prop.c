#include "stages/shibuya/turn_prop.h"
#include "stages/shibuya/spawn.h"

Task *create_stage1_turn_prop(Task *parent, StageObjectPlacement *placement,
                              int sound)
{
    TurnProp *prop = 0;
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    if (id >= 0) {
        prop = (TurnProp *)create_task_with_arg(
            parent, (TaskCallback)update_turn_prop,
            (TaskCallback)draw_turn_prop, (TaskInit)init_turn_prop,
            (TaskCallback)destroy_turn_prop, sizeof(TurnProp), id, placement,
            0);
        if (prop) {
            prop->sound_id = sound;
        }
    }
    return (Task *)prop;
}

void init_turn_prop(TurnProp *prop, StageObjectPlacement *placement)
{
    int i = placement->index;
    prop->state = HIT_MOTION_IDLE;
    prop->placement = placement;
    prop->model = stage_object_models[i];
    prop->textures = stage_object_textures[i];
    prop->motion = placement->data.motion;
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->scale = 1;
    prop->sound_id = 1;
    prop->sound = 0;
    place_turn_prop(prop);
    prop->collision = create_collision_group(stage_object_collision[i]);
    njPopMatrixEx();
    prepare_turn_prop(prop);
}

void destroy_turn_prop(TurnProp *prop)
{
    if (prop->collision) {
        free_collision_group(prop->collision);
    }
    release_task_id(prop->task.id);
    prop->placement->task = 0;
}
