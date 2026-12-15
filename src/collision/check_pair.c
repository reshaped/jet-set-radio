#include "collision/bodies.h"

/* a field of the entry at a byte offset in pair_entries[block]. under
 * CodeWarrior, PAIR_FIELD adds the offset to the field's address */
#ifdef __MWERKS__
#define PAIR_FIELD(type, block, offset, field)                                 \
    (*(type *)((char *)&pair_entries[block]->field + (offset)))

#else
#define PAIR_FIELD(type, block, offset, field)                                 \
    (pair_entries[block][(offset) / sizeof(CollisionEntry)].field)
#endif

/* target is entry j of block i, and is tested only with the bodies after it.
 * each pair of bodies is thus tested once */
void check_pair(CollisionEntry *target, unsigned i, unsigned j)
{
    unsigned offset;

    collision_id = target->id;
    collision_hits = target->hits;
    if (task_used[collision_id]) {
        return;
    }

    /* start after target: each body before it has been tested with it */
    if (++j >= POOL_ENTRIES) {
        ++i;
        j = 0;
    }
    while (i < pair_block) {
        if (j < POOL_ENTRIES) {
            offset = ENTRY_OFFSET(j);
            do {
                query_id = PAIR_FIELD(int, i, offset, id);
                query_hits = PAIR_FIELD(Hit **, i, offset, hits);
                test_pair(target->shape, PAIR_FIELD(void *, i, offset, shape));
                ++j;
                offset += sizeof(CollisionEntry);
            } while (j < POOL_ENTRIES);
        }
        ++i;
        j = 0;
    }
    offset = ENTRY_OFFSET(j);
    while (j < pair_count) {
        query_id = PAIR_FIELD(int, i, offset, id);
        query_hits = PAIR_FIELD(Hit **, i, offset, hits);
        test_pair(target->shape, PAIR_FIELD(void *, pair_block, offset, shape));
        offset += sizeof(CollisionEntry);
        ++j;
    }
}
