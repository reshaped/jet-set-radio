#include "stage_triggers.h"
#include "hud/tricks.h"

int previous_trick_total, trick_total;
TrickEvent *trick_events;

void spawn_trick_events(Task *, StageEvent *);

void set_trick_events(Task *parent, TrickEvent *list)
{
    trick_events = list;
    trick_total = 0;
}

void delete_trick_events(Task *parent)
{
    TrickEvent *entry = trick_events;

    if (entry) {
        for (; entry->points >= 0; ++entry) {
            delete_stage_events(entry->events);
        }
    }
}

void clear_trick_events(Task *parent)
{
    TrickEvent *entry = trick_events;

    if (entry) {
        for (; entry->points >= 0; ++entry) {
            clear_stage_events(entry->events);
        }
    }
}

#pragma opt_common_subs off
void update_trick_events(Task *parent)
{
    TrickEvent *entry = trick_events;

    if (entry) {
        previous_trick_total = trick_total;
        trick_total = get_trick_points();
        for (; entry->points >= 0; ++entry) {
            if (previous_trick_total < entry->points &&
                trick_total >= entry->points) {
                spawn_trick_events(parent, entry->events);
            }
        }
    }
}

void spawn_trick_events(Task *parent, StageEvent *events)
{
    spawn_stage_events(parent, events);
}
