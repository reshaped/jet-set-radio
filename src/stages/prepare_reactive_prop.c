#include "stages/reactive_prop.h"

typedef ReactiveProp ActiveProp;
#include "stages/prop_transform.h"

void prepare_reactive_prop(ReactiveProp *prop)
{
    float x, y, z;
    CollisionGroup *collision;
    float distance = stage_reference_distance_sq(&prop->position);

    njPushMatrix(0);
    z = prop->position.z;
    y = read_y(&prop->position.y);
    x = read_x(&prop->position.x);
    translate(x, y, z);
    rotate_xyz()(0, prop->rotation.x, prop->rotation.y, prop->rotation.z);
    prop->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(prop->task.matrix));
    collision = prop->collision;
    if (collision && !queue_busy) {
        register_collision_track(collision, 0, 0.0F, &prop->hits, prop->task.id,
                                 0);
    } else {
        CLEAR_LIST(prop, hits);
    }
    njPopMatrix(1);
    if (distance < PROP_DRAW_DISTANCE_SQ) {
        create_command(&prop->task, (CommandCallback)draw_reactive_command,
                       (CommandInit)init_reactive_command,
                       (CommandCallback)destroy_reactive_command,
                       sizeof(ReactiveCommand));
    }
}
