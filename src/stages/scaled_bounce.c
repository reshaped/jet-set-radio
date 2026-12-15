#include "stages/place56.h"
#include "stages/scaled_bounce.h"

/* the radius of the sphere an airborne prop registers for its contacts */
#define CONTACT_RADIUS 10

Task *create_scaled_bounce(Task *parent, TaskPlacement *placement, int sound)
{
    ScaledBounce *prop = 0;
    int id = reserve_task_id(TASK_CONTACT_PROP_FIRST, TASK_CONTACT_PROP_LAST);
    if (id >= 0) {
        prop = (ScaledBounce *)create_task_with_arg(
            parent, (TaskCallback)step_scaled_bounce,
            (TaskCallback)draw_scaled_bounce, (TaskInit)init_scaled_bounce,
            (TaskCallback)destroy_scaled_bounce, sizeof(ScaledBounce), id,
            placement, 0);
        if (prop) {
            prop->sound_id = sound;
        }
    }
    return (Task *)prop;
}

void init_scaled_bounce(ScaledBounce *prop, void *arg)
{
    TaskPlacement *placement = arg;
    int i = placement->index;
    prop->placement = placement;
    prop->model = stage_object_models[i];
    prop->textures = stage_object_textures[i];
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->scale.x = placement->scale.x;
    prop->scale.y = placement->scale.y;
    prop->scale.z = placement->scale.z;
    prop->bounds.radius = CONTACT_RADIUS;
    prop->sound_id = 27;
    prop->sound = 0;
    place_scaled_bounce(prop);
    prop->body = create_body(16, 1, 0, stage_object_collision[i]);
    njPopMatrixEx();
    prepare_scaled_bounce(prop);
}

void destroy_scaled_bounce(ScaledBounce *prop)
{
    if (prop->body) {
        free_body(prop->body);
    }
    release_task_id(prop->task.id);
    prop->placement->task = 0;
    if (prop->placement->flags & PLACEMENT_LINKED) {
        prop->placement->flags &= ~PLACEMENT_LINKED;
        prop->placement->data.linked = 0;
    }
}
