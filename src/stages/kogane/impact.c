#include "stages/kogane/impact.h"
#include "stages/kogane/spawn.h"

Task *create_stage2_impact(Task *parent, StageObjectPlacement *placement,
                           int sound)
{
    ImpactProp *prop = 0;
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    if (id >= 0) {
        prop = (ImpactProp *)create_task_with_arg(
            parent, (TaskCallback)update_impact_prop,
            (TaskCallback)draw_impact_prop, (TaskInit)init_impact_prop,
            (TaskCallback)destroy_impact_prop, sizeof(ImpactProp), id,
            placement, 0);
        if (prop) {
            prop->sound_id = sound;
        }
    }
    return (Task *)prop;
}

void init_impact_prop(ImpactProp *prop, StageObjectPlacement *placement)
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
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->sound_id = 8;
    prop->sound = 0;
    place_impact_prop(prop);
    prop->body = create_body(16, 1, 0, stage_object_collision[i]);
    njPopMatrixEx();
    prepare_impact_prop(prop);
}

void destroy_impact_prop(ImpactProp *prop)
{
    if (prop->body) {
        free_body(prop->body);
    }
    release_task_id(prop->task.id);
    prop->placement->task = 0;
}
