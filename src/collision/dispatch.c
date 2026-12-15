#include "system/timer.h"
#include "collision/scan.h"

/* check_collisions sets this to 0 for the trees and to 1 from the moving
 * groups on. nothing in the game reads it */
int collision_dynamic;

#define CHECK_TARGET(name, target, block, index) check_##name(target)
#define CHECK_PAIR(name, target, block, index) check_pair(target, block, index)

#pragma opt_loop_invariants off
#pragma opt_propagation off
#pragma opt_strength_reduction off
/* the trees go first, then the moving groups, the grid and the bodies. hits of
 * one distance keep that order in a list */
void check_collisions(void)
{
    unsigned i, j, start, offset, block_offset;
    start = syTmrGetCount();
    clear_hits();
    clear_segment_hits();
    clear_sphere_hits();
    clear_capsule_hits();
    clear_pair_hits();
    collision_dynamic = 0;
    SCAN_POOL(nodes, CHECK_TARGET)
    collision_dynamic = 1;
    {
        unsigned offset, block_offset;
        SCAN_POOL(group, CHECK_TARGET)
    }
    /* each phase's time in microseconds is measured and dropped */
    syTmrCountToMicro(syTmrDiffCount(start, syTmrGetCount()));

    start = syTmrGetCount();
    check_special();
    syTmrCountToMicro(syTmrDiffCount(start, syTmrGetCount()));

    start = syTmrGetCount();
    {
        unsigned offset, block_offset;
        SCAN_POOL(pair, CHECK_PAIR)
    }
    syTmrCountToMicro(syTmrDiffCount(start, syTmrGetCount()));
}
