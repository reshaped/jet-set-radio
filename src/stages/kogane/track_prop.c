#include "stages/kogane/track_prop.h"
#include "stages/kogane/spawn.h"

Task *create_stage2_track_prop(Task *parent, StageObjectPlacement *placement,
                               int sound)
{
    TrackProp *prop = 0;
    int id = reserve_task_id(TASK_CONTACT_PROP_FIRST, TASK_CONTACT_PROP_LAST);
    if (id >= 0) {
        prop = (TrackProp *)create_task_with_arg(
            parent, (TaskCallback)update_stage2_track_prop,
            (TaskCallback)draw_stage2_track_prop,
            (TaskInit)init_stage2_track_prop,
            (TaskCallback)destroy_stage2_track_prop, sizeof(TrackProp), id,
            placement, 0);
        if (prop) {
            prop->sound_id = sound;
        }
    }
    return (Task *)prop;
}

void init_stage2_track_prop(TrackProp *prop, StageObjectPlacement *placement)
{
    int i = placement->index;
    prop->state = BOUNCE_IDLE;
    prop->placement = placement;
    prop->near_model = stage_object_models[i];
    prop->far_model = stage_object_lod_models ? stage_object_lod_models[i] : 0;
    prop->model = prop->near_model;
    prop->near_textures = stage_object_textures[i];
    prop->far_textures =
        stage_object_lod_textures ? stage_object_lod_textures[i] : 0;
    prop->textures = prop->near_textures;
    prop->track = placement->data.track;
    prop->frame = 0;
    prop->lod_distance_squared = stage_object_lod_distance_squared;
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->scale.x = 1;
    prop->scale.y = 1;
    prop->scale.z = 1;
    prop->bounds.radius = 0.5F;
    prop->sound_id = 28;
    prop->sound = 0;
    prop->sphere = create_sphere(prop->task.id);
    place_stage2_track_prop(prop);
    prop->body = create_body(16, 1, 0, stage_object_collision[i]);
    njPopMatrixEx();
    prepare_stage2_track_prop(prop);
}

void destroy_stage2_track_prop(TrackProp *prop)
{
    if (prop->body) {
        free_body(prop->body);
    }
    if (prop->sphere) {
        free_sphere(prop->sphere);
    }
    release_task_id(prop->task.id);
    prop->placement->task = 0;
}
