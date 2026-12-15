#include "stage_triggers.h"
#include "player/player_input.h"

static ResultEvent *results;

void dispatch_result_event(Task *, StageEvent *);

void set_result_events(Task *parent, ResultEvent *data)
{
    ResultEvent *entry = data;
    results = entry;
    if (entry) {
        while (entry->source) {
            entry->fired = 0;
            entry->unused_status = 0;
            ++entry;
        }
    }
}

void delete_result_events(Task *parent)
{
    ResultEvent *entry = results;
    if (entry) {
        while (entry->source) {
            delete_stage_events(entry->events);
            ++entry;
        }
    }
}

void clear_result_events(Task *parent)
{
    ResultEvent *entry = results;
    if (entry) {
        while (entry->source) {
            clear_stage_events(entry->events);
            ++entry;
        }
    }
}

void update_result_events(Task *parent)
{
    ResultEvent *entry = results;
    if (entry) {
        while (entry->source) {
            StageEvent *source = entry->source;
            if (!entry->fired && source &&
                source->type == EVENT_START_SEQUENCE) {
                StageEventData *data = &source->data;
                if (data->sequence.task &&
                    data->sequence.status == SEQUENCE_TARGET_COMPLETE) {
                    entry->fired = 1;
                    dispatch_result_event(parent, entry->events);
                }
            }
            ++entry;
        }
    }
}

void dispatch_result_event(Task *parent, StageEvent *events)
{
    spawn_stage_events(parent, events);
}
