#include "system/timer.h"
#include "collision/scan.h"

#ifdef NONMATCHING
#include "motion/math.h"
#include <float.h>

/* Each moving group sees the same queries in the same order. Bound their
 * centers separately from the radius to match rounding in bounds_overlap. */
typedef struct {
    float min_x, max_x, min_z, max_z;
    float radius;
} QueryRange;

static int include_queries(QueryRange *range, CollisionEntry **pool,
                           unsigned blocks, unsigned tail, enum HitType type)
{
    for (unsigned b = 0; b <= blocks; ++b) {
        unsigned count = b == blocks ? tail : POOL_ENTRIES;
        for (unsigned i = 0; i < count; ++i) {
            CollisionEntry *entry = &pool[b][i];
            if (task_used[entry->id]) {
                continue;
            }
            const BoundingSphere *bounds;
            if (type == HIT_SEGMENT) {
                bounds = &((Segment *)entry->shape)->bounds;
            } else if (type == HIT_SPHERE) {
                bounds = &((Sphere *)entry->shape)->bounds;
            } else {
                bounds = &((Capsule *)entry->shape)->bounds;
            }
            if (!finite_float_at(&bounds->center.x) ||
                !finite_float_at(&bounds->center.z) ||
                !finite_float_at(&bounds->radius)) {
                return 0;
            }
            float x = bounds->center.x, z = bounds->center.z;
            if (x < range->min_x) {
                range->min_x = x;
            }
            if (x > range->max_x) {
                range->max_x = x;
            }
            if (z < range->min_z) {
                range->min_z = z;
            }
            if (z > range->max_z) {
                range->max_z = z;
            }
            if (bounds->radius > range->radius) {
                range->radius = bounds->radius;
            }
        }
    }
    return 1;
}

static int outside_queries(const CollisionGroup *group, const QueryRange *q)
{
    if (q->min_x > q->max_x) {
        return 1; /* no live query */
    }
    const Bounds *box = &group->bounds;
    return q->max_x < box->min.x - q->radius ||
           q->min_x > box->max.x + q->radius ||
           q->max_z < box->min.z - q->radius ||
           q->min_z > box->max.z + q->radius;
}

static void check_moving_groups(void)
{
    QueryRange range = {FLT_MAX, -FLT_MAX, FLT_MAX, -FLT_MAX, 0};
    int first = 1, filter = 0;
    for (unsigned b = 0; b <= group_block; ++b) {
        unsigned count = b == group_block ? group_count : POOL_ENTRIES;
        for (unsigned i = 0; i < count; ++i) {
            CollisionEntry *target = &group_entries[b][i];
            if (task_used[target->id] ||
                (filter && outside_queries(target->shape, &range))) {
                collision_id = target->id;
                collision_hits = target->hits;
                continue;
            }
            check_group(target);
            /* The first live scan sets the query globals. A skipped scan
             * would leave them pointing at the same final entries. */
            if (first && (b < group_block || i + 1 < count)) {
                first = 0;
                filter = include_queries(&range, segment_entries, segment_block,
                                         segment_count, HIT_SEGMENT) &&
                         include_queries(&range, sphere_entries, sphere_block,
                                         sphere_count, HIT_SPHERE) &&
                         include_queries(&range, capsule_entries, capsule_block,
                                         capsule_count, HIT_CAPSULE);
            }
        }
    }
}
#endif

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
#ifdef NONMATCHING
    check_moving_groups();
#else
    {
        unsigned offset, block_offset;
        SCAN_POOL(group, CHECK_TARGET)
    }
#endif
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
