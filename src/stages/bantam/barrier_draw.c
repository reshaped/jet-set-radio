#include "stages/stage_time.h"
#include "stages/bantam/gate.h"
#include "stages/prop_callbacks.h"

int stage5_barrier_visible(void);

#define BARRIER(task) ((Stage5Barrier *)(task))

void draw_stage5_barrier(Task *task)
{
    if (stage5_barrier_visible() &&
        stage_in_range(BARRIER(task)->position.x, BARRIER(task)->position.z)) {
        njControl3D(NJD_CONTROL_3D_SHADOW);
        camera_distance_squared(&BARRIER(task)->position);
        njSetTexture(BARRIER(task)->textures);
        if (BARRIER(task)->state <= TRIGGER_IDLE) {
            njCnkEasyDrawObject(BARRIER(task)->model);
        } else {
            draw_motion(BARRIER(task)->model, BARRIER(task)->motion,
                        BARRIER(task)->frame, MESH_EASY);
        }
    }
}

void destroy_stage5_barrier(Task *task)
{
    free_body(BARRIER(task)->body);
    release_task_id(task->id);
    BARRIER(task)->placement->task = 0;
}

int stage5_barrier_visible(void)
{
    switch (get_stage_cell()) {
    case 15:
    case 20:
    case 23:
    case 27:
    case 29:
    case 31:
    case 38:
        return 0;
    default:
        return 1;
    }
}
