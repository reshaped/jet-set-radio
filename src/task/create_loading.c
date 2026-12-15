#include "stages/stage_parents.h"
#include "task/attract_readiness.h"

/* the flags keep the task running in every queue state: it disables the
 * queue itself while it waits */
Task *create_loading_task(Task *parent, int *replay_cameras)
{
    return create_task_with_arg(
        parent, update_loading_task, draw_loading_task, init_loading_task,
        destroy_loading_task, sizeof(AreaLoadingTask), TASK_AREA_LOADING,
        replay_cameras, TASK_WHEN_BUSY | TASK_WHEN_PAUSED | TASK_WHEN_DISABLED);
}
