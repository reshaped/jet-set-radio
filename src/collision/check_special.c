#include "collision/scan.h"

#define TEST(name, query, block, index)                                        \
    test_##name##_special(special_target.shape, query)

#pragma opt_loop_invariants off
#pragma opt_propagation off
#pragma opt_strength_reduction off
void check_special(void)
{
    unsigned i, j, offset, block_offset;
    if (!special_target.shape) {
        return;
    }
    collision_id = special_target.id;
    collision_hits = 0;
    if (task_used[collision_id]) {
        return;
    }
    SCAN_QUERIES(TEST)
}
