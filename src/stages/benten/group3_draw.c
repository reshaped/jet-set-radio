#include "timing.h"
#include "draw/fade.h"
#include "stages/benten/script_prop.h"

void draw_stage3_script_prop(Stage3ScriptProp *prop)
{
    if ((prop->flags & SCRIPT_PROP_ENABLED) &&
        in_range_a(prop->position.x, prop->position.z)) {
        njControl3D(0);
        njSetTexture(prop->textures);
        njCnkEasyDrawObject(prop->model);
    }
}

void destroy_stage3_script_prop(Stage3ScriptProp *prop)
{
    free_collision_group(prop->collision);
    release_task_id(prop->task.id);
    prop->placement->task = 0;
    stage3_script_prop = 0;
}

void script_fade_from_black(void)
{
    fade_screen(0xff000000, -(SCREEN_FADE_STEP * MOTION_STEP));
}

void script_fade_to_black(void)
{
    fade_screen(0xff000000, (SCREEN_FADE_STEP * MOTION_STEP));
}
