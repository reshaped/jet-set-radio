#include "object/scene_load.h"

void draw_scene_load(Task *task)
{
}

void ensure_scene_loader(void)
{
    Task *scene = find_task(TASK_SCENE);
    if (!find_task(TASK_SCENE_LOAD)) {
        create_task(scene, (TaskCallback)update_scene_load, draw_scene_load,
                    init_scene_load, destroy_scene_load, sizeof(SceneLoad),
                    TASK_SCENE_LOAD, 0);
    }
}

void delete_scene_loader(void)
{
    delete_task(find_task(TASK_SCENE_LOAD));
}
