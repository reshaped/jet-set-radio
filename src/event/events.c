#include "task/event.h"

int current_event_id = EVENT_NONE;
int previous_event_id = EVENT_NONE;

EventInfo events[EVENT_COUNT] = {
#include "content/events.inc"
};
