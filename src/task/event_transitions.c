#include "task/event.h"

TransitionStep *get_event_script(int id)
{
    if (id < 0 || id > EVENT_COUNT - 1) {
        return 0;
    }
    return event_scripts[id];
}

ArchiveRead *get_event_texture_reads(int id)
{
    if (id < 0 || id > EVENT_COUNT - 1) {
        return 0;
    }
    return event_texture_reads[id];
}
