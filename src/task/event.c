#include "ninja_memory.h"
#include "task/event.h"

int lookup_event(int id, EventInfo *dest)
{
    if (id < 0 || id > EVENT_COUNT - 1) {
        return 0;
    }
    /* &events[id], as a byte offset: an EventInfo is 17 words */
    njMemCopy(dest, (char *)events + ((id << 4) + (unsigned)id) * 4,
              sizeof(EventInfo));
    return 1;
}

int current_event(void)
{
    return current_event_id;
}

void set_current_event(int id)
{
    current_event_id = id;
}

void set_previous_event(int id)
{
    previous_event_id = id;
}
