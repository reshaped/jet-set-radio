#include "stages/knock_prop.h"
#include "stages/kogane/spawn.h"

Task *create_knock_prop(Task *parent, StageObjectPlacement *placement,
                        int sound)
{
    KnockProp *prop = 0;
    int id = reserve_task_id(TASK_CONTACT_PROP_FIRST, TASK_CONTACT_PROP_LAST);
    if (id >= 0) {
        prop = (KnockProp *)create_task_with_arg(
            parent, (TaskCallback)update_knock_prop,
            (TaskCallback)draw_knock_prop, (TaskInit)init_knock_prop,
            (TaskCallback)destroy_knock_prop, sizeof(KnockProp), id, placement,
            0);
        if (prop) {
            prop->sound_id = sound;
        }
    }
    return (Task *)prop;
}

void init_knock_prop(KnockProp *prop, StageObjectPlacement *placement)
{
    int i = placement->index;
    prop->state = KNOCK_IDLE;
    prop->placement = placement;
    prop->near_model = stage_object_models[i];
    prop->far_model = stage_object_lod_models ? stage_object_lod_models[i] : 0;
    prop->model = prop->near_model;
    prop->near_textures = stage_object_textures[i];
    prop->far_textures =
        stage_object_lod_textures ? stage_object_lod_textures[i] : 0;
    prop->textures = prop->near_textures;
    prop->lod_distance_squared = stage_object_lod_distance_squared;
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    /* create_knock_prop replaces this with its sound argument */
    prop->sound_id = 28;
    prop->sound = 0;
    place_knock_prop(prop);
    prop->body = create_body(16, 1, 0, stage_object_collision[i]);
    njPopMatrixEx();
    prepare_knock_prop(prop);
}

void destroy_knock_prop(KnockProp *prop)
{
    if (prop->body) {
        free_body(prop->body);
    }
    release_task_id(prop->task.id);
    prop->placement->task = 0;
}
