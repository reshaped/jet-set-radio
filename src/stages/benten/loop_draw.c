#include "stages/benten/loop.h"

void draw_stage3_loop_prop(Task *task)
{
    Stage3LoopProp *prop = (Stage3LoopProp *)task;
    if (stage_in_range(prop->position.x, prop->position.z)) {
        njControl3D(0);
        njSetTexture(prop->textures);
        draw_motion(prop->model, prop->motion, prop->frame, MESH_EASY);
    }
}

void destroy_stage3_loop_prop(Task *task)
{
    Stage3LoopProp *prop = (Stage3LoopProp *)task;
    free_collision_group(prop->collision);
    free_body(prop->body);
    release_task_id(task->id);
    prop->placement->task = 0;
}
