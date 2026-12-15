#include "timing.h"
#include "stages/shibuya/hit_prop.h"
#include "stages/shibuya/spawn.h"

Task *create_stage1_swing(Task *parent, StageObjectPlacement *placement,
                          int sound)
{
    Stage1Swing *prop = 0;
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    if (id >= 0) {
        prop = (Stage1Swing *)create_task_with_arg(
            parent, (TaskCallback)update_stage1_swing,
            (TaskCallback)draw_stage1_swing, (TaskInit)init_stage1_swing,
            (TaskCallback)destroy_stage1_swing, sizeof(Stage1Swing), id,
            placement, 0);
        if (prop) {
            prop->sound_id = sound;
        }
    }
    return (Task *)prop;
}

void init_stage1_swing(Stage1Swing *prop, StageObjectPlacement *placement)
{
    int i = placement->index;
    prop->state = SWING_IDLE;
    switch (i) {
    case SHIBUYA_SWING_A:
        prop->first = stage1_swing_0;
        prop->second = stage1_swing_1;
        break;
    case SHIBUYA_SWING_B:
        prop->first = stage1_swing_3;
        prop->second = stage1_swing_2;
        break;
    case SHIBUYA_SWING_C:
        prop->first = stage1_swing_5;
        prop->second = stage1_swing_4;
        break;
    case SHIBUYA_SWING_D:
        prop->first = stage1_swing_6;
        prop->second = stage1_swing_7;
        break;
    }
    prop->placement = placement;
    prop->model = stage_object_models[i];
    prop->textures = stage_object_textures[i];
    prop->track = prop->first;
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->scale_z = 1;
    prop->speed = MOTION_STEP;
    prop->sound_id = 1;
    prop->sound = 0;
    place_stage1_swing(prop);
    prop->body = create_body(16, 5, 0, stage_object_collision[i]);
    njPopMatrixEx();
}

void destroy_stage1_swing(Stage1Swing *prop)
{
    free_body(prop->body);
    release_task_id(prop->task.id);
    prop->placement->task = 0;
}
