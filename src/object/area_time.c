#include "stages/stage_time.h"
#include "object/area_events.h"

AreaEvent *area_events;
int area_events_area;
AreaEventCallback area_event_callback;

void set_area_event_callback(AreaEventCallback callback)
{
    area_event_callback = callback;
}

void set_area_events(AreaEvent *events, int area)
{
    area_events = events;
    area_events_area = area;
}

AreaEvent *get_area_events(void)
{
    return area_events;
}

AreaEvent *current_area_wave(AreaEvent *events, int area)
{
    AreaEvent *current = 0;
    if (events) {
        unsigned now = stage_area_elapsed[area];
        for (; events->second >= 0 && AREA_EVENT_TICK(events->second) <= now;
             ++events) {
            if (events->type == AREA_WAVE) {
                current = events;
            }
        }
    }
    return current;
}

void clear_area_waves(AreaEvent *events)
{
    if (events) {
        for (; events->second >= 0; ++events) {
            if (events->type == AREA_WAVE) {
                events->data.task = 0;
            }
        }
    }
}

#pragma opt_common_subs off
AreaEvent *find_area_event(void)
{
    AreaEvent *event;
    if (stage_timer_active) {
        int area = area_events_area;
        if (stage_area == area && area_events) {
            int now = stage_area_elapsed[area];
            event = area_events;
            for (; event->second >= 0; ++event) {
                int tick = AREA_EVENT_TICK(event->second);
                if (tick == now) {
                    return event;
                }
            }
        }
    }
    return 0;
}

void dispatch_area_events(AreaEvent *active)
{
    if (active && stage_timer_active && stage_area == area_events_area &&
        area_events) {
        AreaEvent *event = area_events;
        for (; event->second >= 0; ++event) {
            if (event->second == active->second && event != active &&
                area_event_callback) {
                area_event_callback(event, area_events_area);
            }
        }
    }
}
#pragma opt_common_subs reset
