/* the prop draws only while it lies in range a and view a. only then can
 * it queue its draw command and register its body */
#include "stages/flying_prop.h"
#include "draw/matrix.h"
#include "collision/motion_call.h"

void prepare_flying_prop(FlyingProp *prop)
{
    prop->task.draw = 0;
    if (in_range_a(prop->position.x, prop->position.z) &&
        in_view_a(&prop->position)) {
        njPushMatrix(0);
        njTranslateEx(&prop->position);
        njRotateEx(&prop->rotation, 0);
        scale_matrix(prop->scale.x, prop->scale.y, prop->scale.z);
        prop->task.flags |= TASK_MATRIX;
        njGetMatrix(MATRIX_ARG(prop->task.matrix));
        if (prop->state == FLYING_PROP_IDLE &&
            stage_reference_distance_sq(&prop->position) <
                PROP_DRAW_DISTANCE_SQ) {
            queue_prop_draw(&prop->task, prop->textures, prop->model,
                            prop->motion, prop->frame);
            REGISTER_MOTION(body_track_call, prop->body, 0, 0, &prop->hits,
                            prop->task.id);
        }
        njPopMatrix(1);
        prop->task.draw = (TaskCallback)draw_flying_prop;
    }
}
