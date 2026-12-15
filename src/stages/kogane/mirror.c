#include "timing.h"
#include "stages/kogane/once.h"
#include "stages/kogane/spawn.h"

Task *create_stage2_mirror(Task *parent, StageObjectPlacement *placement,
                           int sound)
{
    OnceProp *prop = 0;
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    if (id >= 0) {
        prop = (OnceProp *)create_task_with_arg(
            parent, (TaskCallback)update_mirror_prop,
            (TaskCallback)draw_mirror_prop, (TaskInit)init_mirror_prop,
            (TaskCallback)destroy_mirror_prop, sizeof(OnceProp), id, placement,
            0);
        if (prop) {
            prop->sound_id = sound;
        }
    }
    return (Task *)prop;
}

void init_mirror_prop(OnceProp *prop, StageObjectPlacement *placement)
{
    int i = placement->index;
    prop->state = HIT_MOTION_IDLE;
    prop->placement = placement;
    prop->near_model = stage_object_models[i];
    prop->far_model = stage_object_lod_models ? stage_object_lod_models[i] : 0;
    prop->model = prop->near_model;
    prop->near_textures = stage_object_textures[i];
    prop->far_textures =
        stage_object_lod_textures ? stage_object_lod_textures[i] : 0;
    prop->textures = prop->near_textures;
    prop->lod_distance_squared = stage_object_lod_distance_squared;
    prop->motion = placement->data.motion;
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->scale_z = 1;
    prop->frame = 0;
    prop->speed = MOTION_STEP;
    prop->sound_id = 1;
    prop->sound = 0;
    place_once_prop(prop);
    prop->body = create_body(16, 5, 0, stage_object_collision[i]);
    njPopMatrixEx();
}

void destroy_mirror_prop(OnceProp *prop)
{
    if (prop->body) {
        free_body(prop->body);
    }
    release_task_id(prop->task.id);
    prop->placement->task = 0;
}
