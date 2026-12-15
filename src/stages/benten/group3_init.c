#include "stages/benten/script_prop.h"

void init_stage3_script_prop(Stage3ScriptProp *prop, void *arg)
{
    Stage3Placement *p = arg;
    int index;

    prop->state = SCRIPT_PROP_INIT;
    prop->flags = 0;
    index = p->index;
    prop->placement = p;
    prop->model = stage3_group3_models[index];
    prop->textures = stage3_group3_textures[index];
    prop->position = p->position;
    prop->rotation.x = p->rotation.x;
    prop->rotation.y = p->rotation.y;
    prop->rotation.z = p->rotation.z;
    prop->scale.x = p->scale.x;
    prop->scale.y = p->scale.y;
    prop->scale.z = p->scale.z;
    prop->collision = create_collision_group(stage3_group3_collision[index]);
}
