#include "timing.h"
#include "stages/shibuya/gate.h"
#include "stages/shibuya/spawn.h"

Task *create_stage1_gate(Task *parent, StageObjectPlacement *placement,
                         int sound)
{
    Stage1Swing *prop = 0;
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    if (id >= 0) {
        prop = (Stage1Swing *)create_task_with_arg(
            parent, (TaskCallback)update_stage1_gate,
            (TaskCallback)draw_stage1_gate, (TaskInit)init_stage1_gate,
            (TaskCallback)destroy_stage1_gate, sizeof(Stage1Swing), id,
            placement, 0);
        if (prop) {
            prop->sound_id = sound;
        }
    }
    return (Task *)prop;
}

void init_stage1_gate(Stage1Swing *prop, StageObjectPlacement *placement)
{
    int i = placement->index;
    prop->state = SWING_IDLE;
    prop->placement = placement;
    prop->model = stage_object_models[i];
    prop->textures = stage_object_textures[i];
    /* track starts null, as create_task_with_arg left first null. the gate
     * draws its model's own pose until a hit sets track */
    prop->track = prop->first;
    prop->first = stage1_gate_first_track;
    prop->second = stage1_gate_second_track;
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

void destroy_stage1_gate(Stage1Swing *prop)
{
    if (prop->body) {
        free_body(prop->body);
    }
    release_task_id(prop->task.id);
    prop->placement->task = 0;
}
