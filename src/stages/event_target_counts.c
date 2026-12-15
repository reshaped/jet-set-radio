#include "stages/stage_parents.h"
#include "stages/stage_events.h"
#include "stages/stage_targets.h"
#include "enemy/enemy_group.h"
#include "player/player_input.h"

static inline void clear_finished_group(StageEvent *event, Task *enemies)
{
    if (enemies) {
        StageEventData *data = &event->data;
        EnemyGroup *group = (EnemyGroup *)data->enemy.task;
        if (group && (group->flags & ENEMY_GROUP_EMPTY)) {
            delete_task(&group->task);
            data->enemy.task = 0;
        }
    }
}

void update_event_target_counts(Task *parent)
{
    StageEvent **lists;
    StageEvent *event;
    Task *enemies;
    Task *objects;
    StageEventData *data;
    int all_completed, goal_completed;

    all_completed = 0;
    goal_completed = 0;
    lists = target_event_lists;
    enemies = find_task(TASK_ENEMY_PARENT);
    objects = find_task(TASK_EVENT_OBJECTS);

    if (lists) {
        for (; *lists; ++lists) {
            for (event = *lists; event->type; ++event) {
                switch (event->type) {
                case EVENT_SPAWN_ENEMY:
                    clear_finished_group(event, enemies);
                    break;
                case EVENT_SPAWN_LINKED_ENEMY:
                    data = &event->data;
                    if (enemies) {
                        EnemyGroup *group =
                            (EnemyGroup *)data->linked_enemy.task;
                        if (group && (group->flags & ENEMY_GROUP_EMPTY)) {
                            delete_task(&group->task);
                            data->linked_enemy.task = 0;
                            data->linked_enemy.target = 0;
                        }
                    }
                    /* the record keeps spray_started and completed once its
                     * target sets them. a target deleted with its group
                     * still counts */
                    if (data->linked_enemy.target &&
                        data->linked_enemy.target->spray_started) {
                        data->linked_enemy.spray_started = 1;
                    }
                    if (data->linked_enemy.target &&
                        data->linked_enemy.target->completed) {
                        data->linked_enemy.completed = 1;
                    }
                    if (data->linked_enemy.completed) {
                        ++all_completed;
                        if (data->linked_enemy.counts_for_goal == 1) {
                            ++goal_completed;
                        }
                    }
                    break;
                case EVENT_START_SEQUENCE:
                    data = &event->data;
                    if (objects &&
                        data->sequence.status == SEQUENCE_TARGET_COMPLETE) {
                        ++all_completed;
                        ++goal_completed;
                    }
                    break;
                }
            }
        }
        all_completed_event_targets = all_completed;
        goal_completed_event_targets = goal_completed;
    }
}
