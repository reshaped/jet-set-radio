#include "stages/benten/district.h"
#include "stages/flying_prop.h"

#pragma opt_propagation off
void init_flying_prop(FlyingProp *prop, void *arg)
{
    TaskPlacement *placement = arg;
    int id = placement->index;
    prop->state = FLYING_PROP_IDLE;
    prop->placement = placement;
    prop->model = stage_object_models[id];
    prop->textures = stage_object_textures[id];
    prop->body = create_body(16, 1, 0, stage_object_collision[id]);
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->scale.x = placement->scale.x;
    prop->scale.y = placement->scale.y;
    prop->scale.z = placement->scale.z;
    prop->frame = 0;
    prop->timer = 0;
    switch (id) {
    case BENTEN_FLYING_A:
        prop->motion = STAGE_MOTION(STAGE3_OFFSET(0x2a1164));
        break;
    case BENTEN_FLYING_B:
        prop->motion = STAGE_MOTION(STAGE3_OFFSET(0x2a1498));
        break;
    case BENTEN_FLYING_C:
        prop->motion = STAGE_MOTION(STAGE3_OFFSET(0x2a1934));
        break;
    case BENTEN_CONTACT_A:
        prop->motion = STAGE_MOTION(STAGE3_OFFSET(0x298ee0));
        break;
    default:
        prop->motion = placement->data.motion;
        break;
    }
    prepare_flying_prop(prop);
}
#pragma opt_propagation on

void destroy_flying_prop(Task *task)
{
    FlyingProp *prop = (FlyingProp *)task;
    free_body(prop->body);
    release_task_id(task->id);
    prop->placement->task = 0;
}
