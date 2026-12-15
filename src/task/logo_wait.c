#include "task/scene.h"

void scene_wait_logo(Scene *scene)
{
    if (!find_task(TASK_LOGO)) {
        scene->step = scene_load_replay;
    }
}
