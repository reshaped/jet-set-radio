#include "event_handlers.h"
#include "object/route_marker.h"

void init_route_marker_events(Task *parent)
{
}

void clear_route_marker_events(Task *parent)
{
}

void show_stage_route_marker(Task *parent, StageEvent *event)
{
    Task *task;
    Task *owner = find_task(TASK_HUD_ROOT);
    task = find_task(TASK_ROUTE_MARKER);
    if (owner) {
        StageEventData *data = &event->data;
        float x = (unsigned)data->values[0];
        float y = (unsigned)data->values[1];
        float z = (unsigned)data->values[2];
        int mode = data->values[3];

        if (!task) {
            if (create_route_marker(owner)) {
                show_route_marker(mode, x, y, z);
            }
        } else {
            show_route_marker(mode, x, y, z);
        }
    }
}

void delete_stage_route_marker(Task *parent, StageEvent *event)
{
    Task *task = find_task(TASK_ROUTE_MARKER);
    if (task) {
        delete_task(task);
    }
}
