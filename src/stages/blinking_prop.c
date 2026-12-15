#include "stages/blinking_prop.h"

void init_blinking_prop(BlinkingProp *prop, void *arg)
{
    TaskPlacement *placement = arg;
    int i;
    prop->state = BLINK_INIT;
    i = placement->index;
    prop->placement = placement;
    prop->model = stage_object_models[i];
    prop->textures = stage_object_textures[i];
    prop->motion = placement->data.motion;
    prop->frame = 0;
    prop->timer = 0;
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->scale.x = placement->scale.x;
    prop->scale.y = placement->scale.y;
    prop->scale.z = placement->scale.z;
    prop->body = create_body(16, 1, 0, stage_object_collision[i]);
}
