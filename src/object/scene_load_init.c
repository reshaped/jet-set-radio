#include "object/scene_load.h"

void init_scene_load(Task *task)
{
    SceneLoad *load = (SceneLoad *)task;
    load->state = LOAD_START;
    load->scene = (Scene *)find_task(TASK_SCENE);
}

void destroy_scene_load(Task *task)
{
}
