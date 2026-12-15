#include "stages/benten/props.h"
#include "draw/matrix.h"
#include "collision/motion_call.h"
#include "stages/motion_prop.h"

void prepare_stage3_knock_prop(Stage3KnockProp *prop)
{
    prop->task.draw = 0;
    if (in_range_a(prop->position.x, prop->position.z) &&
        in_view_a(&prop->position)) {
        njPushMatrix(0);
        translate(prop->position.x, prop->position.y, prop->position.z);
        njRotateXYZ(0, prop->rotation.x, prop->rotation.y, prop->rotation.z);
        scale_matrix(prop->scale.x, prop->scale.y, prop->scale.z);
        prop->task.flags |= TASK_MATRIX;
        njGetMatrix(MATRIX_ARG(prop->task.matrix));

        if (!prop->state && stage_reference_distance_sq(&prop->position) <
                                PROP_DRAW_DISTANCE_SQ) {
            queue_prop_draw(&prop->task, prop->textures, prop->model, 0, 0.0F);
            REGISTER_MOTION(body_track_call, prop->body, 0, 0, &prop->hits,
                            prop->task.id);
        }
        njPopMatrix(1);
        prop->task.draw = (TaskCallback)draw_stage3_knock_prop;
    }
}
