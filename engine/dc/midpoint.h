#ifndef JGR_DC_MIDPOINT_H
#define JGR_DC_MIDPOINT_H

/* nonzero while the midpoint picture draws. a draw callback skips its changes
 * to the game's state then, so a split tick makes them once */
int port_is_midpoint(void);

#if defined(DREAMCAST) && SHINE_SCENERY
#include "task/ids.h"

/* Capture visits occupied slots while the task tree defines draw order.
 * Reused slots advance their generation counter. */
extern unsigned port_task_count;
extern unsigned short port_task_slots[TASK_COUNT];
extern unsigned short port_task_generation[TASK_COUNT];
#endif

#endif
