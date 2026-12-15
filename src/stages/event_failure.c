#include "event_handlers.h"
#include "object/stage_play.h"

void init_failure_events(Task *parent)
{
}

void reset_failure_events(Task *parent)
{
}

void event_request_stage_failure(Task *parent, StageEvent *event)
{
    int busy = timed_clear_requested() || time_up_requested() ||
               stage_clear_requested() || target_clear_requested();
    if (!busy) {
        set_stage_failure_request(1);
    }
}
