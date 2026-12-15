#include "task/logo_script.h"

void scene_load_replay(Scene *scene)
{
    if (!find_task(TASK_TRANSITION)) {
        /* the rows go by StageGroup, from STAGE_SHIBUYA. the title cycle
         * never reaches STAGE_FINAL, whose row repeats STAGE_BENTEN's */
        StagePair scripts[] = {
            {{LOAD_REPLAY, 0}, {TRANSITION_END, 0}},
            {{LOAD_REPLAY, 1}, {TRANSITION_END, 0}},
            {{LOAD_REPLAY, 2}, {TRANSITION_END, 0}},
            {{LOAD_REPLAY, 2}, {TRANSITION_END, 0}},
            {{LOAD_REPLAY, 3}, {TRANSITION_END, 0}},
#ifdef JGR_JP
            {{LOAD_REPLAY, 4}, {TRANSITION_END, 0}},
#endif
        };
        START_ROW_TRANSITION(&scene->task, scene->selection.sequence, scripts);
        scene->step = scene_enter_opening_logo;
    }
}
