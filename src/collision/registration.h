#ifndef JGR_COLLISION_REGISTRATION_H
#define JGR_COLLISION_REGISTRATION_H

#include "collision/query.h"

/* clear *hits for a registration of shape by task id, unless hits is null.
 * the original never returns for a null shape, and returns 1 for any other.
 * the port returns 0 for a null shape or an id at TASK_COUNT or past. its
 * caller then queues nothing */
static inline int begin_registration(void *shape, Hit **hits, int id)
{
#ifndef NONMATCHING
    if (!shape) {
        for (;;) {
        }
    }
#endif
    if (hits) {
        *hits = 0;
    }
#ifdef NONMATCHING
    return shape && (unsigned)id < TASK_COUNT;
#else
    return 1;
#endif
}

static inline void set_collision_entry(CollisionEntry *entry, void *shape,
                                       Hit **hits, int id)
{
#ifdef NONMATCHING
    if (!entry) {
        return;
    }
#endif
    entry->shape = shape;
    entry->hits = hits;
    entry->id = id;
}

#endif
