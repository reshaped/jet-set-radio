/* the program has one fade task, and a second request returns it */
#pragma opt_common_subs off
#include "draw/fade.h"
#include "task/factories.h"

Task *create_fade_task(Task *parent)
{
    Task *task = find_task(TASK_FADE);
    if (task) {
        return task;
    }
    return create_task(parent, update_fade_task, draw_fade_task, init_fade_task,
                       destroy_fade_task, FADE_TASK_SIZE, TASK_FADE,
                       TASK_WHEN_BUSY);
}
