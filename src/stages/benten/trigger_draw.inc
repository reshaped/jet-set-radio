#include "stages/benten/trigger.h"

void TRIGGER_DRAW(TriggerProp *prop)
{
    if (in_range_a(prop->position.x, prop->position.z)) {
        njControl3D(NJD_CONTROL_3D_SHADOW);
        njSetTexture(prop->textures);
        draw_motion(prop->model, prop->motion, prop->frame, MESH_EASY);
    }
}

void TRIGGER_DESTROY(TriggerProp *prop)
{
    free_body(prop->body);
    release_task_id(prop->task.id);
    prop->placement->task = 0;
}
