#include "task/transition_call.h"
#include "task/stage.h"

void scene_load_skater(Scene *scene)
{
    /* TASK_DEMO_STAGE_LOADER is the garage's loader of the chosen district */
    if (!find_task(TASK_TRANSITION) && !find_task(TASK_DEMO_STAGE_LOADER)) {
        int id = scene->selection.character;
        /* skater_steps[id], a row of five steps */
        START_TRANSITION(&scene->task, (unsigned char *)&skater_steps +
                                           ((id << 2) + (unsigned)id) *
                                               sizeof(TransitionStep));
        scene->step = scene_load_promo;
    }
}
