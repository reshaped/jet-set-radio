/* the includer defines FLAG, the group flag the entries wait for. it also
 * names each function, from SET to DISPATCH. an entry fires once when the group
 * its source spawned holds FLAG. it fires again only after its source has held
 * no task */
#include "stage_triggers.h"
#include "enemy/enemy_group.h"

static EnemyFlagEvent *entries;

void DISPATCH(Task *, StageEvent *);

void SET(Task *parent, EnemyFlagEvent *data)
{
    EnemyFlagEvent *entry = data;
    entries = entry;
    if (entry) {
        while (entry->source) {
            entry->fired = 0;
            ++entry;
        }
    }
}

void DELETE(Task *parent)
{
    EnemyFlagEvent *entry = entries;
    if (entry) {
        while (entry->source) {
            delete_stage_events(entry->events);
            ++entry;
        }
    }
}

void CLEAR(Task *parent)
{
    EnemyFlagEvent *entry = entries;
    if (entry) {
        while (entry->source) {
            clear_stage_events(entry->events);
            ++entry;
        }
    }
}

int CHECK(EnemyGroup *group, int argument)
{
    if (group && (group->flags & FLAG)) {
        return 1;
    }
    return 0;
}

static inline void check_enemy_flag(Task *parent, EnemyFlagEvent *entry,
                                    Task *task)
{
    if (task) {
        if (CHECK((EnemyGroup *)task, entry->argument) && !entry->fired) {
            entry->fired = 1;
            DISPATCH(parent, entry->events);
        }
    } else {
        entry->fired = 0;
    }
}

void UPDATE(Task *parent)
{
    EnemyFlagEvent *entry = entries;
    if (entry) {
        while (entry->source) {
            StageEvent *source = entry->source;
            if (source) {
                switch (source->type) {
                case EVENT_SPAWN_ENEMY: {
                    StageEventData *data = &source->data;
                    check_enemy_flag(parent, entry, data->enemy.task);
                    break;
                }
                case EVENT_SPAWN_LINKED_ENEMY: {
                    StageEventData *data = &source->data;
                    check_enemy_flag(parent, entry, data->linked_enemy.task);
                    break;
                }
                }
            }
            ++entry;
        }
    }
}

void DISPATCH(Task *parent, StageEvent *events)
{
    spawn_stage_events(parent, events);
}
