#include "timing.h"
#include "stages/kogane/swing.h"
#include "stages/kogane/spawn.h"

Task *create_swing_prop(Task *parent, StageObjectPlacement *placement,
                        int sound)
{
    SwingProp *prop = 0;
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    if (id >= 0) {
        prop = (SwingProp *)create_task_with_arg(
            parent, (TaskCallback)update_swing_prop,
            (TaskCallback)draw_swing_prop, (TaskInit)init_swing_prop,
            (TaskCallback)destroy_swing_prop, sizeof(SwingProp), id, placement,
            TASK_WHEN_BUSY);
        if (prop) {
            prop->sound_id = sound;
            if (placement->index == KOGANE_SLOW_SWING) {
                prop->speed = 0.5F * MOTION_STEP;
            }
        }
    }
    return (Task *)prop;
}

void init_swing_prop(SwingProp *prop, StageObjectPlacement *placement)
{
    int i = placement->index;
    prop->state = SWING_IDLE;
    prop->placement = placement;
    prop->motion = placement->data.motion;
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
    prop->scale = 1;
    prop->speed = MOTION_STEP;
    prop->sound_id = 1;
    prop->sound = 0;
    place_swing_prop(prop);
    prop->body = create_body(16, 5, 0, stage_object_collision[i]);
    njPopMatrixEx();
}

void destroy_swing_prop(SwingProp *prop)
{
    if (prop->body) {
        free_body(prop->body);
    }
    release_task_id(prop->task.id);
    prop->placement->task = 0;
}
