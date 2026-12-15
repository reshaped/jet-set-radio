#include "stage_events.h"
#include "stage_targets.h"

int event_target_active(StageEvent *event)
{
    StageEventData *data = &event->data;
    TargetState *target = data->linked_enemy.target;

    if (target && target->active) {
        return 1;
    }
    return 0;
}

int event_target_total(void)
{
    return goal_completed_event_targets;
}
