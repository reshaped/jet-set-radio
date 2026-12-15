#include "stage_events.h"

int goal_completed_event_targets;
int all_completed_event_targets;
StageEvent **target_event_lists;

void set_target_event_lists(Task *parent, StageEvent **events)
{
    StageEvent *event;

    target_event_lists = events;
    all_completed_event_targets = 0;
    goal_completed_event_targets = 0;
    if (events) {
        for (; *events; ++events) {
            for (event = *events; event->type; ++event) {
                if (event->type == EVENT_SPAWN_LINKED_ENEMY) {
                    StageEventData *data = &event->data;
                    data->linked_enemy.spray_started = 0;
                    data->linked_enemy.completed = 0;
                }
            }
        }
    }
}

void delete_target_event_lists(Task *parent)
{
    StageEvent **lists = target_event_lists;

    if (lists) {
        for (; *lists; ++lists) {
            delete_stage_events(*lists);
        }
    }
}

void clear_target_event_lists(Task *parent)
{
    StageEvent **lists = target_event_lists;

    if (lists) {
        for (; *lists; ++lists) {
            clear_stage_events(*lists);
        }
    }
}
