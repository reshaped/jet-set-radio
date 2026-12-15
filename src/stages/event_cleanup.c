#include "stages/stage_parents.h"
#include "stage_events.h"

void delete_stage_events(StageEvent *event)
{
    Task *enemies = find_task(TASK_ENEMY_PARENT);
    Task *effects = find_task(TASK_STAGE_EFFECTS);
    Task *objects = find_task(TASK_EVENT_OBJECTS);
    if (event) {
        while (event->type) {
            switch (event->type) {
            case EVENT_SPAWN_ENEMY:
                if (enemies) {
                    StageEventData *data = &event->data;
                    if (data->enemy.task) {
                        delete_task(data->enemy.task);
                        data->enemy.task = 0;
                    }
                }
                break;
            case EVENT_SPAWN_LINKED_ENEMY:
                if (effects) {
                    StageEventData *data = &event->data;
                    if (data->linked_enemy.task) {
                        delete_task(data->linked_enemy.task);
                        /* @bug the US release leaves linked_enemy.task
                         * pointing at the deleted task */
#if defined(NONMATCHING) || defined(JGR_JP) || defined(JGR_EU)
                        data->linked_enemy.task = 0;
#endif
                    }
#ifdef NONMATCHING
                    data->linked_enemy.target = 0;
#endif
                }
                break;
            case EVENT_START_SEQUENCE:
                if (objects) {
                    StageEventData *data = &event->data;
                    if (data->sequence.task) {
                        delete_task(data->sequence.task);
                        data->sequence.task = 0;
                    }
                }
                break;
            case EVENT_SPAWN_MODEL:
                if (effects) {
                    StageEventData *data = &event->data;
                    if (data->spawn.child) {
                        delete_task(data->spawn.child);
                        data->spawn.child = 0;
                    }
                }
                break;
            }
            ++event;
        }
    }
}

void clear_stage_events(StageEvent *event)
{
    if (event) {
        while (event->type) {
            switch (event->type) {
            case EVENT_SPAWN_ENEMY: {
                StageEventData *data = &event->data;
                data->enemy.task = 0;
                break;
            }
            case EVENT_SPAWN_LINKED_ENEMY: {
                StageEventData *data = &event->data;
                data->linked_enemy.task = 0;
#ifdef NONMATCHING
                data->linked_enemy.target = 0;
#endif
                break;
            }
            case EVENT_START_SEQUENCE: {
                StageEventData *data = &event->data;
                data->sequence.task = 0;
                break;
            }
            case EVENT_SPAWN_MODEL: {
                StageEventData *data = &event->data;
                data->spawn.child = 0;
                break;
            }
            }
            ++event;
        }
    }
}
