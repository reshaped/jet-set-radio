#include "stages/view.h"
#include "task/stage.h"
#include "event_crossings.h"

Vec3 crossing_position;
CrossingEvent *crossing_events;

void dispatch_crossing_events(Task *parent, StageEvent *events);

void set_crossing_events(Task *parent, CrossingEvent *entry)
{
    Vec3 *point;
    crossing_events = entry;
    point = stage_spawn_position();
    crossing_position.x = point->x;
    crossing_position.y = point->y;
    crossing_position.z = point->z;
    if (entry) {
        while (entry->shape) {
            prepare_quad(entry->shape);
            entry->mask = entry->initial;
            ++entry;
        }
    }
}

void delete_crossing_events(Task *parent)
{
    CrossingEvent *entry = crossing_events;
    if (entry) {
        while (entry->shape) {
            delete_stage_events(entry->events);
            ++entry;
        }
    }
}

void clear_crossing_events(Task *parent)
{
    CrossingEvent *entry = crossing_events;
    if (entry) {
        while (entry->shape) {
            clear_stage_events(entry->events);
            ++entry;
        }
    }
}

void update_crossing_events(Task *parent)
{
    CrossingEvent *entry = crossing_events;
    Line line;
    Vec3 last, *point;
    if (entry) {
        last = crossing_position;
        point = get_stage_reference();
        crossing_position.x = point->x;
        crossing_position.y = point->y;
        crossing_position.z = point->z;
        line.origin.x = last.x;
        line.origin.y = last.y;
        line.origin.z = last.z;
        line.direction.x = crossing_position.x - line.origin.x;
        line.direction.y = crossing_position.y - line.origin.y;
        line.direction.z = crossing_position.z - line.origin.z;

        while (entry->shape) {
            if (entry->mask) {
                switch (entry->mode) {
                case CROSSING_QUAD:
                    if (in_quad_bounds(entry->shape, &line)) {
                        int side = quad_intersection(entry->shape, &line);
                        if (side & entry->mask) {
                            dispatch_crossing_events(parent, entry->events);
                        }
                    }
                    break;
                }
            }
            ++entry;
        }
    }
}

void dispatch_crossing_events(Task *parent, StageEvent *events)
{
    spawn_stage_events(parent, events);
}
