#include "task/transition_call.h"
#include "task/stage.h"

void scene_load_attract_set(Scene *scene)
{
    if (!find_task(TASK_TRANSITION)) {
        int variant = stage_variant();
        START_TRANSITION(&scene->task, stage_variants[variant]);
        scene->step = scene_load_attract_area;
    }
}
