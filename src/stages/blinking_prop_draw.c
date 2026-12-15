/* update_blinking_prop sets BLINK_HIDDEN on the hidden ticks of the blink */
#include "stages/blinking_prop.h"

void draw_blinking_prop(BlinkingProp *prop)
{
    if (!(prop->flags & BLINK_HIDDEN) &&
        in_range_a(prop->position.x, prop->position.z)) {
        njControl3D(0);
        njSetTexture(prop->textures);
        draw_motion(prop->model, prop->motion, prop->frame, MESH_EASY);
    }
}

void destroy_blinking_prop(Task *task)
{
    BlinkingProp *prop = (BlinkingProp *)task;
    free_body(prop->body);
    release_task_id(task->id);
    prop->placement->task = 0;
}
