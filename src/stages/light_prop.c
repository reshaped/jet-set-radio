#include "stages/light_prop.h"
#include "stages/kogane/spawn.h"

/* the radius of the sphere an airborne prop registers for its contacts */
#define CONTACT_RADIUS 0.5F

Task *create_light_prop(Task *parent, StageObjectPlacement *placement,
                        int sound)
{
    LightProp *prop = 0;
    int id = reserve_task_id(TASK_CONTACT_PROP_FIRST, TASK_CONTACT_PROP_LAST);
    if (id >= 0) {
        prop = (LightProp *)create_task_with_arg(
            parent, (TaskCallback)update_light_prop,
            (TaskCallback)draw_light_prop, (TaskInit)init_light_prop,
            (TaskCallback)destroy_light_prop, sizeof(LightProp), id, placement,
            0);
        if (prop) {
            prop->sound_id = sound;
        }
    }
    return (Task *)prop;
}

void init_light_prop(LightProp *prop, StageObjectPlacement *placement)
{
    int i = placement->index;
    prop->state = BOUNCE_IDLE;
    prop->placement = placement;
    prop->model = stage_object_models[i];
    prop->object_state = stage_object_state;
    prop->textures = stage_object_textures[i];
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->scale.x = 1;
    prop->scale.y = 1;
    prop->scale.z = 1;
    prop->bounds.radius = CONTACT_RADIUS;
    prop->sound_id = 28;
    prop->sound = 0;
    prop->sphere = create_sphere(prop->task.id);
    place_light_prop(prop);
    prop->body = create_body(16, 9, 0, stage_object_collision[i]);
    njPopMatrixEx();
    prepare_light_prop(prop);
}

void destroy_light_prop(LightProp *prop)
{
    if (prop->body) {
        free_body(prop->body);
    }
    if (prop->sphere) {
        free_sphere(prop->sphere);
    }
    release_task_id(prop->task.id);
    prop->placement->task = 0;
    if (prop->placement->flags & PLACEMENT_LINKED) {
        prop->placement->flags &= ~PLACEMENT_LINKED;
        prop->placement->data.linked = 0;
    }
}
