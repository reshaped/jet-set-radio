#ifndef JGR_EVENT_CROSSINGS_H
#define JGR_EVENT_CROSSINGS_H

#include "stages/stage_events.h"
#include "stages/quads.h"

enum { CROSSING_QUAD = 0 };

/* each check takes the stage reference's move since the last check. an entry
 * fires its events when that move crosses shape in a direction mask holds,
 * QUAD_FORWARD or QUAD_BACKWARD. a mask of 0 disables the entry. only mode
 * CROSSING_QUAD fires */
typedef struct CrossingEvent {
    CellQuad *shape;
    int initial, mask, mode;
    StageEvent *events;
} CrossingEvent;

/* entry may be null. a null shape ends its list. set_crossing_events
 * prepares each quad, resets each mask to initial and starts the first move
 * at the spawn position */
void set_crossing_events(Task *parent, CrossingEvent *entry);
void delete_crossing_events(Task *parent);
void clear_crossing_events(Task *parent);
void update_crossing_events(Task *parent);

/* the current stage record's crossing list, or null */
CrossingEvent *stage_crossing_events(void);

#endif
