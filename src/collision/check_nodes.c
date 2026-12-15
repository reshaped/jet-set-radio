#include "collision/scan.h"

#define TEST(name, query, block, index) test_##name##_nodes(target, query)

#pragma opt_loop_invariants off
#pragma opt_propagation off
#pragma opt_strength_reduction off
void check_nodes(CollisionEntry *target)
{
    unsigned i, j, offset, block_offset;
    collision_id = target->id;
    collision_hits = target->hits;
    if (task_used[collision_id]) {
        return;
    }
    SCAN_QUERIES(TEST)
}
