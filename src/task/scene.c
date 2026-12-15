#include "player/skater.h"
#include "task/stage.h"
#include "runtime.h"
#include "system/timer.h"
#include "draw/ninja_state.h"
#include "task/scene.h"

void update_scene_flag(Scene *scene, int id);

int clear_scene_slots(void)
{
    Scene *scene = (Scene *)find_task(TASK_SCENE);
    if (!scene) {
        return 0;
    }
    scene->previous = SCENE_NONE;
    scene->current = SCENE_NONE;
    scene->requested = SCENE_NONE;
    return 1;
}

int enter_scene(int id)
{
    Scene *scene = (Scene *)find_task(TASK_SCENE);
    if (!scene) {
        return 0;
    }
    scene->previous = scene->current;
    scene->current = id;
    scene->requested = SCENE_NONE;
    update_scene_flag(scene, id);
    return 1;
}

int request_scene(int id)
{
    Scene *scene = (Scene *)find_task(TASK_SCENE);
    if (!scene) {
        return 0;
    }
    if (id < 0 || id > SCENE_ID_MAX) {
        return 0;
    }
    scene->requested = id;
    return 1;
}

int requested_scene(void)
{
    Scene *scene = (Scene *)find_task(TASK_SCENE);
    if (scene) {
        return scene->requested;
    }
    return 0;
}

int previous_scene(void)
{
    Scene *scene = (Scene *)find_task(TASK_SCENE);
    if (scene) {
        return scene->previous;
    }
    return 0;
}

void update_scene_flag(Scene *scene, int id)
{
    switch (id) {
    case SCENE_TITLE:
        scene->scene_flag = 0;
        break;
    case SCENE_LOGO_PAGES:
    case SCENE_GARAGE:
    case SCENE_LOAD:
    case SCENE_SAVE:
        scene->scene_flag = 1;
        break;
    }
}

int set_next_task(int next_task)
{
    Scene *scene = (Scene *)find_task(TASK_SCENE);
    if (!scene) {
        return 0;
    }
    scene->next_task = next_task;
    return 1;
}

void scene_init(Scene *scene)
{
    scene->step = scene_load_opening;
    scene->next_task = -1;
    scene->selection.character = SKATER_BEAT;
    scene->selection.stage_group = STAGE_SHIBUYA;
    scene->selection.stage_index = 1;
    scene->selection.sequence = STAGE_BANTAM;
    scene->scene_flag = 0;
    clear_scene_slots();
    request_scene(SCENE_OPENING);
    njSetBackColor(OPAQUE_BLACK, OPAQUE_BLACK, OPAQUE_BLACK);
    srand(syTmrGetCount());
}
