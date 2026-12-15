#include "draw/ninja_state.h"
#include "stages/bantam/swing.h"
#include "stages/group.h"
#include "stages/prop_callbacks.h"

#define SWING(task) ((Stage5Swing *)(task))

void draw_stage5_swing(Task *task)
{
    if (in_range_a(SWING(task)->position.x, SWING(task)->position.z)) {
        if (SWING(task)->state >= SWING_FADE) {
            njControl3D(NJD_CONTROL_3D_SHADOW |
                        NJD_CONTROL_3D_CNK_CONSTANT_ATTR |
                        NJD_CONTROL_3D_OFFSET_MATERIAL);
            njSetConstantAttr(-1, NJD_FST_UA);
            set_constant_material(&SWING(task)->color);
        } else {
            njControl3D(NJD_CONTROL_3D_SHADOW);
        }
        apply_cell_lighting();
        camera_distance_squared(&SWING(task)->position);
        njSetTexture(SWING(task)->textures);
        draw_motion(SWING(task)->model, SWING(task)->motion, SWING(task)->frame,
                    MESH_EASY);
    }
}

void destroy_stage5_swing(Task *task)
{
    free_body(SWING(task)->body);
    release_task_id(task->id);
    SWING(task)->placement->task = 0;
}
