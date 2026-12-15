#include "task/attract_readiness.h"
#include "task/transition_call.h"
#include "task/stage.h"

void scene_load_attract_skater(Scene *scene)
{
    if (!find_task(area_loader_id)) {
        int id = scene->selection.character;
        /* skater_base_steps[id], a row of three steps */
        START_TRANSITION(&scene->task, (unsigned char *)&skater_base_steps +
                                           ((id << 1) + (unsigned)id) *
                                               sizeof(TransitionStep));
        scene->step = scene_wait_attract_skater;
    }
}
