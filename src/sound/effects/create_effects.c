#include "task/factories.h"
#include "sound/effects.h"

Task *create_effects_task(Task *parent)
{
    return create_task(
        parent, (TaskCallback)update_effects_task,
        (TaskCallback)draw_effects_task, (TaskCallback)init_effects_task,
        (TaskCallback)destroy_effects_task, sizeof(EffectsTask), EFFECTS_TASK,
        TASK_WHEN_DISABLED | TASK_WHEN_PAUSED | TASK_WHEN_BUSY);
}
