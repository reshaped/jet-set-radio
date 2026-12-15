#include "stage_triggers.h"
#include "stage_targets.h"
#include "object/area_message.h"
#include "stages/stage_events.h"

TargetEvent *target_events;

void spawn_target_events(Task *, StageEvent *);

void init_message_events(Task *parent)
{
    (void)parent;
}

void clear_message_events(Task *parent)
{
    (void)parent;
}

void show_stage_message(Task *parent, StageEvent *event)
{
    Task *display = find_task(TASK_AREA_MESSAGE);

    if (display) {
        StageEventData *data = &event->data;
        area_message(display, data->message.id, data->message.text,
                     data->message.language);
    }
}

void set_target_events(Task *parent, TargetEvent *list)
{
    target_events = list;
    if (list) {
        while (list->kind) {
            list->active = 0;
            ++list;
        }
    }
}

void delete_target_events(Task *parent)
{
    TargetEvent *entry = target_events;

    if (entry) {
        for (; entry->kind; ++entry) {
            delete_stage_events(entry->events);
        }
    }
}

void clear_target_events(Task *parent)
{
    TargetEvent *entry = target_events;

    if (entry) {
        for (; entry->kind; ++entry) {
            clear_stage_events(entry->events);
        }
    }
}

void update_target_events(Task *parent)
{
    TargetEvent *entry = target_events;

    if (entry) {
        for (; entry->kind; ++entry) {
            if (!entry->events) {
                continue;
            }
            switch (entry->kind) {
            case TARGET_IN_AREA:
                if (stage_target_active(entry->area, entry->index)) {
                    if (!entry->active) {
                        entry->active = 1;
                        spawn_target_events(parent, entry->events);
                    }
                } else {
                    entry->active = 0;
                }
                break;
            case TARGET_FROM_EVENT:
                if (event_target_active(entry->source)) {
                    if (!entry->active) {
                        entry->active = 1;
                        spawn_target_events(parent, entry->events);
                    }
                } else {
                    entry->active = 0;
                }
                break;
            }
        }
    }
}

void spawn_target_events(Task *parent, StageEvent *events)
{
    spawn_stage_events(parent, events);
}
