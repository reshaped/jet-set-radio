#include "stages/shibuya/motion_prop.h"
#include "stages/shibuya/spawn.h"

Task *create_stage1_motion_prop(Task *parent, StageObjectPlacement *placement,
                                int sound)
{
    Stage1MotionProp *prop = 0;
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    if (id >= 0) {
        prop = (Stage1MotionProp *)create_task_with_arg(
            parent, (TaskCallback)update_stage1_motion_prop,
            (TaskCallback)draw_stage1_motion_prop,
            (TaskInit)init_stage1_motion_prop,
            (TaskCallback)destroy_stage1_motion_prop, sizeof(Stage1MotionProp),
            id, placement, PROP_DRAW_FLAGS);
        if (prop) {
            prop->sound_id = sound;
        }
    }
    return (Task *)prop;
}

void init_stage1_motion_prop(Stage1MotionProp *prop,
                             StageObjectPlacement *placement)
{
    int i = placement->index;
    prop->state = HIT_MOTION_IDLE;
    prop->placement = placement;
    prop->motion = placement->data.motion;
    prop->model = stage_object_models[i];
    prop->textures = stage_object_textures[i];
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->frame = 0;
    prop->sound_id = 1;
    prop->sound = 0;
    place_stage1_motion_prop(prop);
    prop->body = create_body(16, 1, 0, stage_object_collision[i]);
    njPopMatrixEx();
    prepare_stage1_motion_prop(prop);
}

void destroy_stage1_motion_prop(Stage1MotionProp *prop)
{
    if (prop->body) {
        free_body(prop->body);
    }
    release_task_id(prop->task.id);
    prop->placement->task = 0;
}
