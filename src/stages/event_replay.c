#include "event_handlers.h"
#include "object/stage_play.h"

void init_replay_events(Task *parent)
{
}

void clear_replay_events(Task *parent)
{
}

void event_start_replay(Task *parent, StageEvent *event)
{
    start_replay(parent, event->data.values[0]);
}
