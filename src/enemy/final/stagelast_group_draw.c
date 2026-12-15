#include "draw/ninja_state.h"
#include "task/demo_capture.h"
#include "enemy/final/stagelast_group.h"
#include "draw/matrix.h"
#include "motion/discrete.h"

void draw_group_target(Task *task)
{
    GroupTarget *group = (GroupTarget *)task;
    njControl3D(NJD_CONTROL_3D_SHADOW);
    njSetTexture(group->textures);
    draw_motion_frame(group->model, group->motion, group->frame, MESH_EASY);
    if (!queue_busy) {
        njControl3D(0);
#ifdef NONMATCHING
        if (!group->target ||
            (unsigned)group->target->object->group >= CAPTURE_SLOT_COUNT) {
            return;
        }
#endif
        njSetTexture(*capture_slots[group->target->object->group]);
        njPushMatrixEx();
        njMultiMatrix(0, MATRIX_ARG(group->target->parent_matrix));
        njCnkSimpleDrawObject(group->target->model);
        if (!group->target->completed && !group->target->active) {
            njPushMatrixEx();
            njTranslate(0, group->target->object->marker.x,
                        group->target->object->marker.y,
                        group->target->object->marker.z);
            njUnitRotPortion(0);
            njScale(0, group->target->object->scale.x,
                    -group->target->object->scale.y,
                    -group->target->object->scale.z);
            draw_motion(group->effect, group->effect_motion,
                        group->effect_frame, MESH_SIMPLE);
            njPopMatrixEx();
        }
        njPopMatrixEx();
    }
}
