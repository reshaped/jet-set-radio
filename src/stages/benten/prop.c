#include "collision/motion_call.h"
#include "stages/benten/script_prop.h"

#define ACTIVE_DISTANCE_SQ 40000.0F

void update_stage3_script_prop(Stage3ScriptProp *prop)
{
    switch (prop->state) {
    case SCRIPT_PROP_INIT:
        prop->state = SCRIPT_PROP_START;
        break;
    case SCRIPT_PROP_START:
        prop->state = SCRIPT_PROP_ACTIVE;
        break;
    case SCRIPT_PROP_ACTIVE:
        break;
    case SCRIPT_PROP_REMOVE:
        delete_task(&prop->task);
        break;
    }
    njPushMatrixEx();
    njTranslateEx(&prop->position);
    njRotateEx(&prop->rotation, 0);
    njScaleEx(&prop->scale);
    prop->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(prop->task.matrix));
    if (stage_reference_distance_sq(&prop->position) < ACTIVE_DISTANCE_SQ) {
        queue_prop_draw(&prop->task, prop->textures, prop->model, 0, 0);
        if (prop->flags & SCRIPT_PROP_ENABLED) {
            REGISTER_MOTION(collision_track_call, prop->collision, 0, 0,
                            &prop->hits, prop->task.id);
            /* @bug once the enabled prop is hit, the update loops forever
             * here */
            if (prop->hits) {
                for (;;) {
                }
            }
        }
    }
    njPopMatrixEx();
}
