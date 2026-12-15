#include "stages/animated_prop.h"

Task *create_animated_prop(Task *parent, Stage2Placement *placement, int sound)
{
    AnimatedProp *prop = 0;
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    if (id >= 0) {
        prop = (AnimatedProp *)create_task_with_arg(
            parent, (TaskCallback)update_animated_prop,
            (TaskCallback)draw_animated_prop, (TaskInit)init_animated_prop,
            (TaskCallback)destroy_animated_prop, sizeof(AnimatedProp), id,
            placement, 0);
        if (prop) {
            prop->sound_id = sound;
        }
    }
    return (Task *)prop;
}

/* create the body while the matrix place_prop pushes is current, pop that
 * matrix, and prepare the draw */
static inline void create_body_and_prepare(AnimatedProp *prop, int i)
{
    place_prop(prop);
    prop->body = create_body(16, 1, 0, stage_object_collision[i]);
    njPopMatrixEx();
    prepare_animated_prop(prop);
}

void init_animated_prop(AnimatedProp *prop, Stage2Placement *placement)
{
    int i = placement->index;
    prop->state = HIT_MOTION_IDLE;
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
    prop->scale.x = 1;
    prop->scale.y = 1;
    prop->scale.z = 1;
    prop->frame = 0;
    prop->sound_id = 1;
    prop->sound_bank = BANK_STAGE_SHOT;
    prop->sound = 0;
    create_body_and_prepare(prop, i);
}

void destroy_animated_prop(AnimatedProp *prop)
{
    if (prop->body) {
        free_body(prop->body);
    }
    release_task_id(prop->task.id);
    prop->placement->task = 0;
}

void init_scaled_prop(AnimatedProp *prop, TaskPlacement *placement)
{
    int i = placement->index;
    prop->state = HIT_MOTION_IDLE;
    prop->scaled = placement;
    prop->motion = placement->data.motion;
    prop->model = stage_object_models[i];
    prop->textures = stage_object_textures[i];
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->scale.x = placement->scale.x;
    prop->scale.y = placement->scale.y;
    prop->scale.z = placement->scale.z;
    prop->frame = 0;
    prop->sound_id = 1;
    prop->sound_bank = BANK_STAGE_SHOT;
    prop->sound = 0;
    create_body_and_prepare(prop, i);
}

void destroy_scaled_prop(AnimatedProp *prop)
{
    if (prop->body) {
        free_body(prop->body);
    }
    release_task_id(prop->task.id);
    prop->scaled->task = 0;
}
