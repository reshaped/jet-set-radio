/* with common subexpressions off, each last + ID_OFFSET below is computed
 * where it is written */
#pragma opt_common_subs off
#include "task/task.h"

enum {
    RESERVED_BASE = TASK_STAGE_SPAWN_FIRST,
    RESERVED_COUNT = TASK_AREA_GRAFFITI_LAST - RESERVED_BASE + 1,
    ID_OFFSET = -RESERVED_BASE
};
/* one flag for each ID from TASK_STAGE_SPAWN_FIRST to
 * TASK_AREA_GRAFFITI_LAST. the registry plays no part: an ID stays reserved
 * until release_task_id, with or without a task under it */
signed char reserved_ids[RESERVED_COUNT];

int reserve_task_id(unsigned first, unsigned last)
{
    unsigned i;

#ifdef NONMATCHING
    if (first < RESERVED_BASE || last < first ||
        last >= RESERVED_BASE + RESERVED_COUNT) {
        return -1;
    }
#endif
    i = first + ID_OFFSET;
    while (i <= last + ID_OFFSET && reserved_ids[i]) {
        ++i;
    }
    if (i <= last + ID_OFFSET) {
        reserved_ids[i] = 1;
        return i + RESERVED_BASE;
    }
    return -1;
}

void release_task_id(unsigned id)
{
    id -= RESERVED_BASE;
    if (id < RESERVED_COUNT) {
        reserved_ids[id] = 0;
    }
}
