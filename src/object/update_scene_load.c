#include "task/transition_call.h"
#include "object/scene_load.h"
#include "task/stage.h"

void update_scene_load(SceneLoad *load)
{
    int index;
    Scene *scene;

    switch (load->state) {
    case LOAD_START:
        load->state = LOAD_WAIT_TRANSITION;
        break;
    case LOAD_WAIT_TRANSITION:
        if (!find_task(TASK_TRANSITION)) {
            load->state = LOAD_GROUP;
        }
        break;
    case LOAD_GROUP:
        scene = load->scene;
        START_TRANSITION(&load->task,
                         stage_groups[scene->selection.stage_group]
                                     [scene->selection.stage_index]);
        load->state = LOAD_WAIT_GROUP;
        break;
    case LOAD_WAIT_GROUP:
        if (!find_task(TASK_TRANSITION)) {
            load->state = LOAD_VARIANT;
        }
        break;
    case LOAD_VARIANT:
        index = stage_variant();
        START_TRANSITION(&load->task, stage_variants[index]);
        load->state = LOAD_WAIT_VARIANT;
        break;
    case LOAD_WAIT_VARIANT:
        if (!find_task(TASK_TRANSITION)) {
            load->state = LOAD_DONE;
        }
        break;
    case LOAD_DONE:
        delete_task(&load->task);
        break;
    }
}
