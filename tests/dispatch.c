#include <assert.h>
#include <stddef.h>
#include <string.h>
#include "collision/scan.h"

int task_used[TASK_COUNT], collision_id;
Hit **collision_hits;
SpecialTarget special_target;

enum { TOTAL = 2 * POOL_ENTRIES + 3 };

/* the scan a visitor serves, the first index of calls */
#define VISIT_NODES 0
#define VISIT_GROUP 1
#define VISIT_SPECIAL 2
#define VISIT_KINDS 3

/* the query shape a visitor serves, the second index of calls */
#define QUERY_SEGMENT 0
#define QUERY_SPHERE 1
#define QUERY_CAPSULE 2
#define QUERY_SHAPES 3

/* the five clear_ stubs each set one bit of cleared, 1 to 16 */
#define ALL_CLEARED 31
/* check_collisions times three phases: the target scans, the special target
 * and the pairs. it reads the timer before and after each */
#define TIMER_READS 6

static CollisionEntry targets[TOTAL], queries[QUERY_SHAPES][TOTAL];
static Segment segment;
static Sphere sphere;
static Capsule capsule;
static CollisionGroup group;
static Hit *heads[TOTAL];
static unsigned calls[VISIT_KINDS][QUERY_SHAPES], pairs, cleared, ticks;
static int special;

#define POOL(name)                                                             \
    unsigned name##_count, name##_block;                                       \
    CollisionEntry *name##_entries[POOL_BLOCKS]
POOL(nodes);
POOL(group);
POOL(pair);
POOL(segment);
POOL(sphere);
POOL(capsule);

unsigned syTmrGetCount(void)
{
    return ++ticks;
}
unsigned syTmrDiffCount(unsigned start, unsigned end)
{
    assert(end == start + 1);
    return 1;
}
unsigned syTmrCountToMicro(unsigned count)
{
    assert(count == 1);
    return count;
}

void clear_hits(void)
{
    cleared |= 1;
}
void clear_segment_hits(void)
{
    cleared |= 2;
}
void clear_sphere_hits(void)
{
    cleared |= 4;
}
void clear_capsule_hits(void)
{
    cleared |= 8;
}
void clear_pair_hits(void)
{
    cleared |= 16;
}

static void visit(unsigned kind, unsigned shape, void *target,
                  CollisionEntry *query)
{
    unsigned n = calls[kind][shape]++;
    assert(cleared == ALL_CLEARED &&
           collision_dynamic == (kind != VISIT_NODES));
    assert(query == &queries[shape][n % TOTAL]);
    if (kind == VISIT_SPECIAL) {
        assert(target == &special && !collision_hits && collision_id == TOTAL);
    } else {
        unsigned index = n / TOTAL;
        if (index >= POOL_ENTRIES) {
            ++index;
        }
        assert(target == &targets[index] && collision_id == (int)index);
        assert(collision_hits == &heads[index]);
    }
}

#define VISITORS(name, shape)                                                  \
    void test_##name##_nodes(CollisionEntry *t, CollisionEntry *q)             \
    {                                                                          \
        visit(VISIT_NODES, shape, t, q);                                       \
    }                                                                          \
    void test_##name##_group(CollisionEntry *t, CollisionEntry *q)             \
    {                                                                          \
        visit(VISIT_GROUP, shape, t, q);                                       \
    }                                                                          \
    void test_##name##_special(void *data, CollisionEntry *q)                  \
    {                                                                          \
        visit(VISIT_SPECIAL, shape, data, q);                                  \
    }
VISITORS(segment, QUERY_SEGMENT)
VISITORS(sphere, QUERY_SPHERE)
VISITORS(capsule, QUERY_CAPSULE)

void check_pair(CollisionEntry *target, unsigned block, unsigned index)
{
    assert(target == &targets[pairs] && block == pairs / POOL_ENTRIES &&
           index == pairs % POOL_ENTRIES);
    ++pairs;
}

#ifdef NONMATCHING
static void check_range(unsigned expected)
{
    for (unsigned i = 0; i < QUERY_SHAPES; ++i) {
        calls[VISIT_GROUP][i] = 0;
    }
    check_collisions();
    for (unsigned i = 0; i < QUERY_SHAPES; ++i) {
        assert(calls[VISIT_GROUP][i] == expected * TOTAL);
    }
    assert(collision_id == TOTAL - 1 && collision_hits == &heads[TOTAL - 1]);
}

static void test_group_range(void)
{
    CollisionGroup far = {.bounds = {{100, 0, 100}, {101, 0, 101}}};
    nodes_block = pair_block = nodes_count = pair_count = 0;
    special_target.shape = 0;
    for (unsigned i = 3; i < TOTAL; ++i) {
        targets[i].shape = &far;
    }
    /* The first live group primes the query state even when it is far.
     * A removed task's shape may already have been freed. */
    targets[0].shape = &far;
    targets[POOL_ENTRIES].shape = 0;
    queries[QUERY_SEGMENT][1] = (CollisionEntry){.id = POOL_ENTRIES};
    segment.bounds = (BoundingSphere){{1, 0, -3}, 2};
    group.bounds = (Bounds){{3, 0, -5}, {4, 0, -4}};
    check_range(3);
    group.bounds.min.x = 3.01F;
    check_range(1);
    sphere.bounds = (BoundingSphere){{3.5F, 0, -5}, 0};
    check_range(3);

    /* 0.5 - 2^24 rounds to -2^24. Testing center + radius instead
     * would reject the touching groups. */
    segment.bounds.center = sphere.bounds.center = capsule.bounds.center =
        (Vec3){-0x1p24F, 0, 0};
    capsule.bounds.radius = 0x1p24F;
    group.bounds = (Bounds){{0.5F, 0, 0}, {1, 0, 0}};
    check_range(3);

    /* A nonfinite query leaves every decision to the regular scan. */
    unsigned invalid = 0x7fc00000U;
    memcpy(&sphere.bounds.center.x, &invalid, sizeof invalid);
    check_range(TOTAL - 1);
}
#endif

int main(void)
{
    unsigned i;
    check_collisions();
    assert(cleared == ALL_CLEARED && !pairs && ticks == TIMER_READS);
    cleared = 0;
    for (i = 0; i < TOTAL; ++i) {
        targets[i].shape = &group;
        targets[i].id = i;
        queries[QUERY_SEGMENT][i].shape = &segment;
        queries[QUERY_SPHERE][i].shape = &sphere;
        queries[QUERY_CAPSULE][i].shape = &capsule;
        targets[i].hits = &heads[i];
    }
    for (i = 0; i <= TOTAL / POOL_ENTRIES; ++i) {
        nodes_entries[i] = group_entries[i] = pair_entries[i] =
            &targets[i * POOL_ENTRIES];
        segment_entries[i] = &queries[QUERY_SEGMENT][i * POOL_ENTRIES];
        sphere_entries[i] = &queries[QUERY_SPHERE][i * POOL_ENTRIES];
        capsule_entries[i] = &queries[QUERY_CAPSULE][i * POOL_ENTRIES];
    }
    nodes_block = group_block = pair_block = TOTAL / POOL_ENTRIES;
    segment_block = sphere_block = capsule_block = TOTAL / POOL_ENTRIES;
    nodes_count = group_count = pair_count = TOTAL % POOL_ENTRIES;
    segment_count = sphere_count = capsule_count = TOTAL % POOL_ENTRIES;
    special_target.shape = &special;
    special_target.id = TOTAL;
    /* the node and group scans skip the target whose task is in use */
    task_used[POOL_ENTRIES] = 1;
    check_collisions();
    assert(pairs == TOTAL && ticks == 12);
    /* with its task in use, the special target adds no calls */
    task_used[TOTAL] = 1;
    check_special();
    for (i = 0; i < QUERY_SHAPES; ++i) {
        assert(calls[VISIT_NODES][i] == (TOTAL - 1) * TOTAL);
        assert(calls[VISIT_GROUP][i] == (TOTAL - 1) * TOTAL);
        assert(calls[VISIT_SPECIAL][i] == TOTAL);
    }
#ifdef NONMATCHING
    test_group_range();
#endif
    return 0;
}
