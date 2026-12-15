#include "stages/bantam/gate.h"
#include "stages/prop_callbacks.h"

#define GATE(task) ((Stage5Gate *)(task))

void draw_stage5_gate(Task *task)
{
    if (in_range_a(GATE(task)->position.x, GATE(task)->position.z)) {
        njControl3D(NJD_CONTROL_3D_SHADOW);
        camera_distance_squared(&GATE(task)->position);
        njSetTexture(GATE(task)->textures);
        draw_motion(GATE(task)->model, GATE(task)->motion, GATE(task)->frame,
                    MESH_EASY);
    }
}

void destroy_stage5_gate(Task *task)
{
    free_body(GATE(task)->body);
    free_collision_group(GATE(task)->front);
    free_collision_group(GATE(task)->back);
    release_task_id(task->id);
    GATE(task)->placement->task = 0;
}
