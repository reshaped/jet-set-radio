#include "event_handlers.h"
#include "stages/stage_parents.h"
#include "stages/stage_targets.h"
#include "object/mission_set.h"
#include "task/demo_capture.h"
#include "enemy/enemy_group.h"
#include "enemy/enemy_tracking.h"

void init_enemy_events(Task *parent)
{
}

void clear_enemy_events(Task *parent)
{
}

EnemySpawn *mission_enemy_spawns(int index)
{
    EnemySpawn **table = mission_enemy_spawn_table();
#ifdef NONMATCHING
    if (index < 0) {
        return 0;
    }
#endif
    return table ? table[index] : 0;
}

StageObject *mission_enemy_target(int index)
{
    StageObject **table = mission_enemy_target_table();
#ifdef NONMATCHING
    if (index < 0) {
        return 0;
    }
#endif
    return table ? table[index] : 0;
}

EnemyTrigger *mission_enemy_triggers(int index)
{
    EnemyTrigger **table = mission_enemy_trigger_table();
#ifdef NONMATCHING
    if (index < 0) {
        return 0;
    }
#endif
    return table ? table[index] : 0;
}

static inline void delete_enemy_event(StageEvent *event)
{
    switch (event->type) {
    case EVENT_SPAWN_ENEMY: {
        StageEventData *data = &event->data;
        if (data->enemy.task) {
            delete_task(data->enemy.task);
            data->enemy.task = 0;
        }
        break;
    }
    case EVENT_SPAWN_LINKED_ENEMY: {
        StageEventData *data = &event->data;
        if (data->linked_enemy.task) {
            delete_task(data->linked_enemy.task);
            data->linked_enemy.task = 0;
            data->linked_enemy.target = 0;
        }
        break;
    }
    }
}

void reset_enemy_event(Task *parent, StageEvent *event)
{
    if (find_task(TASK_ENEMY_PARENT) && event) {
        delete_enemy_event(event);
    }
}

void spawn_enemy_event(Task *parent, StageEvent *event)
{
    Task *owner = find_task(TASK_ENEMY_PARENT);
    if (owner) {
        StageEventData *data;
        EnemySpawn *spawns;
        reset_enemy_event(parent, event);
        data = &event->data;
        spawns = mission_enemy_spawns(data->enemy.id);
        if (!data->enemy.task && spawns) {
            data->enemy.task = (Task *)create_enemy_group(owner, spawns);
        }
    }
}

void spawn_linked_enemy_event(Task *parent, StageEvent *event)
{
    Task *owner = find_task(TASK_ENEMY_PARENT);
    if (owner) {
        StageEventData *data;
        EnemySpawn *spawns;
        reset_enemy_event(parent, event);
        data = &event->data;
        spawns = mission_enemy_spawns(data->linked_enemy.id);
        if (!data->linked_enemy.task && spawns) {
            data->linked_enemy.task = (Task *)create_enemy_group(owner, spawns);
            if (data->linked_enemy.task) {
                StageObject *object =
                    mission_enemy_target(data->linked_enemy.target_id);
#ifdef NONMATCHING
                if (!object || (unsigned)object->group >= CAPTURE_SLOT_COUNT ||
                    !capture_slots[object->group]) {
                    return;
                }
#endif
                data->linked_enemy.target =
                    attach_enemy_target(data->linked_enemy.task, object,
                                        *capture_slots[object->group]);
            }
        }
    }
}

void delete_target_enemy(Task *parent, StageEvent *event)
{
    if (find_task(TASK_ENEMY_PARENT)) {
        StageEvent *target = event->data.target;
        if (target) {
            delete_enemy_event(target);
        }
    }
}

void stop_target_enemy(Task *parent, StageEvent *event)
{
    if (find_task(TASK_ENEMY_PARENT)) {
        StageEvent *target = event->data.target;
        if (target) {
            switch (target->type) {
            case EVENT_SPAWN_ENEMY: {
                StageEventData *data = &target->data;
                EnemyGroup *group = (EnemyGroup *)data->enemy.task;
                if (group) {
                    if (group->flags & ENEMY_GROUP_EMPTY) {
                        delete_task(&group->task);
                        data->enemy.task = 0;
                    } else {
                        stop_enemy_group(group);
                        data->enemy.task = 0;
                    }
                }
                break;
            }
            case EVENT_SPAWN_LINKED_ENEMY: {
                StageEventData *data = &target->data;
                EnemyGroup *group = (EnemyGroup *)data->linked_enemy.task;
                if (group) {
                    if (group->flags & ENEMY_GROUP_EMPTY) {
                        delete_task(&group->task);
                        data->linked_enemy.task = 0;
                    } else {
                        stop_enemy_group(group);
                        data->linked_enemy.task = 0;
                        data->linked_enemy.target = 0;
                    }
                }
                break;
            }
            }
        }
    }
}

void signal_target_enemy(Task *parent, StageEvent *event)
{
    if (find_task(TASK_ENEMY_PARENT)) {
        StageEvent *target = event->data.target;
        if (target) {
            switch (target->type) {
            case EVENT_SPAWN_ENEMY: {
                StageEventData *data = &target->data;
                EnemyGroup *group = (EnemyGroup *)data->enemy.task;
                if (group) {
                    if (group->flags & ENEMY_GROUP_EMPTY) {
                        delete_task(&group->task);
                        data->enemy.task = 0;
                    } else {
                        trigger_enemy_group(group);
                    }
                }
                break;
            }
            case EVENT_SPAWN_LINKED_ENEMY: {
                StageEventData *data = &target->data;
                EnemyGroup *group = (EnemyGroup *)data->linked_enemy.task;
                if (group) {
                    if (group->flags & ENEMY_GROUP_EMPTY) {
                        delete_task(&group->task);
                        data->linked_enemy.task = 0;
                    } else {
                        trigger_enemy_group(group);
                    }
                }
                break;
            }
            }
        }
    }
}

void delete_stage_enemies(Task *parent, StageEvent *event)
{
    if (find_task(TASK_ENEMY_PARENT)) {
        StageEvent **lists = stage_event_lists();
        if (lists) {
            while (*lists) {
                StageEvent *entry = *lists;
                while (entry->type) {
                    delete_enemy_event(entry);
                    ++entry;
                }
                ++lists;
            }
        }
    }
}

void set_enemy_triggers(Task *parent, StageEvent *event)
{
    StageEventData *data = &event->data;
    enemy_triggers = mission_enemy_triggers(data->values[0]);
}
