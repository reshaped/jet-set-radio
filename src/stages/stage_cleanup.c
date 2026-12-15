#include "stages/stage_parents.h"
#include "object/stage_play.h"
#include "stages/group.h"

/* set the play task's step, if there is a play task. once the task waits
 * to end the stage, a further ending step is dropped */
void set_play_step_unless_ending(int step)
{
    PlayTask *task = (PlayTask *)find_task(TASK_PLAY);

    if (!task) {
        return;
    }
    if (step == PLAY_STAGE_CLEAR || step == PLAY_TIMED_CLEAR ||
        step == PLAY_STAGE_FAILED || step == PLAY_EXIT || step == PLAY_SKIP) {
        int prev = task->step;
        if (prev == PLAY_WAIT_RESULTS || prev == PLAY_WAIT_RETRY ||
            prev == PLAY_WAIT_EXIT || prev == PLAY_WAIT_SKIP) {
            return;
        }
    }
    task->step = step;
}

static inline void delete_by_id(int id)
{
    Task *task = find_task(id);
    if (task) {
        delete_task(task);
    }
}

void delete_stage_effects(void)
{
    delete_by_id(TASK_SPRAY_CANS);
    delete_by_id(TASK_HEALTH_PICKUPS);
    delete_by_id(TASK_GRAFFITI_PICKUPS);
    delete_by_id(TASK_ENEMY_PARENT);
    delete_by_id(TASK_EVENT_SLOTS);
    delete_by_id(TASK_STAGE_EFFECTS);
    delete_by_id(TASK_EVENT_OBJECTS);
    delete_by_id(TASK_EVENT_MODELS);
    delete_by_id(TASK_CELL_OBJECTS);
    delete_by_id(TASK_SELECTION_EVENTS);
    delete_by_id(TASK_TARGETS);
    delete_by_id(TASK_STAGE_DISPLAYS);
    delete_by_id(TASK_STAGE5_MOTION);
}

void delete_stage_group(void)
{
    njSetBackColor(OPAQUE_BLACK, OPAQUE_BLACK, OPAQUE_BLACK);
    delete_stage_effects();
    delete_by_id(TASK_STAGE);
}
