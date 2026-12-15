#include "draw/ninja_state.h"
#include "draw/chunk_light.h"
#include "stages/models.h"
#include "enemy/final/stagelast_alt.h"

void draw_stagelast_alt(Task *task)
{
    LastGroup *group = (LastGroup *)task;
    njControl3D(NJD_CONTROL_3D_SHADOW);
    njSetTexture(group->textures);
    draw_motion(group->model, group->motion, group->frame, MESH_SIMPLE);
    if (group->flags & FINAL_ALT_CLEAR) {
        njSetTexture(stagelast_set23_textures);
        njPushMatrixEx();
        njMultiMatrix(0, MATRIX_ARG(stagelast_joint63));
        draw_toon_object(stagelast_set23_model);
        njPopMatrixEx();
    }
}
