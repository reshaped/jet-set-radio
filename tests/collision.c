#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include "collision/bodies.h"
#include "collision/regions.h"

int task_used[TASK_COUNT];
static int allocated, hits;
static Vec3 first[4], second[4], *expected;

/* test_tree's sphere query: its tag, the tag of the face it hits and its
 * task id */
#define SPHERE_TAG 3
#define FACE_TAG 17
#define QUERY_ID 13

void *syMalloc(unsigned size)
{
    ++allocated;
    return malloc(size);
}

void syFree(void *ptr)
{
    --allocated;
    free(ptr);
}

float vector_distance(Vec3 *a, Vec3 *b)
{
    float x = a->x - b->x, y = a->y - b->y, z = a->z - b->z;
    return sqrtf(x * x + y * y + z * z);
}

void sphere_special(void *data)
{
    (void)data;
    assert(0);
}

void sphere_face(Vec3 *vertices, Face *face)
{
    assert(face->tag == collision_tag);
    assert(vertices == expected && collision_tag == FACE_TAG &&
           query_tag == SPHERE_TAG);
    ++hits;
}

void sphere_moving_face(Vec3 *a, Vec3 *b, Face *face)
{
    assert(b == (expected == first ? second : first));
    sphere_face(a, face);
}

enum { PAIRS = 2 * POOL_ENTRIES + 3 };
static CollisionBody shapes[PAIRS];
static int visits[PAIRS][PAIRS];

static Hit *heads[PAIRS];

void test_pair(CollisionBody *target, CollisionBody *query)
{
    assert(collision_id >= 0 && collision_id < query_id && query_id < PAIRS);
    assert(target == &shapes[collision_id] && query == &shapes[query_id]);
    assert(collision_hits == &heads[collision_id] &&
           query_hits == &heads[query_id]);
    ++visits[collision_id][query_id];
}

static void test_pairs(void)
{
    int i, j;
    for (i = 0; i < PAIRS; ++i) {
        CollisionEntry *entry = alloc_pair();
        entry->id = i;
        entry->shape = &shapes[i];
        entry->hits = &heads[i];
    }
    task_used[1] = 1;
    check_pair(&pair_entries[0][1], 0, 1);
    task_used[1] = 0;
    for (i = 0; i < PAIRS; ++i) {
        check_pair(&pair_entries[i / POOL_ENTRIES][i % POOL_ENTRIES],
                   i / POOL_ENTRIES, i % POOL_ENTRIES);
    }
    for (i = 0; i < PAIRS; ++i) {
        for (j = 0; j < PAIRS; ++j) {
            assert(visits[i][j] == (i < j));
        }
    }
    clear_pair();
    assert(!allocated && !pair_count && !pair_block);
}

static void test_blocks(void)
{
    int i;
    for (i = 0; i <= 100; ++i) {
        CollisionEntry *entry = alloc_sphere();
        entry->id = i;
        assert(allocated == 1 + i / POOL_ENTRIES);
        assert(sphere_block == (i + 1U) / POOL_ENTRIES);
        assert(sphere_count == (i + 1U) % POOL_ENTRIES);
    }
    for (i = 0; i <= 100; ++i) {
        assert(sphere_entries[i / POOL_ENTRIES][i % POOL_ENTRIES].id == i);
    }
    clear_sphere();
    assert(!sphere_block && !sphere_count && !allocated);
    assert(!sphere_entries[0] && !sphere_entries[1] && !sphere_entries[2]);
}

static void test_tree(void)
{
    Bounds box = {{-1, -1, -1}, {1, 1, 1}};
    Sphere sphere = {{{2, 0, 0}, 1}, 4, SPHERE_TAG};
    Face faces[] = {{box, NULL, 0, 4, FACE_TAG}, {box, NULL, 0, 1, 18}};
    Geometry geometry = {first, faces, 4, 2};
    CollisionNode leaf = {5, 4, &geometry, 0, box};
    CollisionNode root = {1, 4, &leaf, 0, box};
    CollisionEntry query = {&sphere, 0, QUERY_ID}, target = {&root, 0, 14};
    MovingGeometry moving = {{first, second}, faces, 4, 2, 0};
    CollisionPart part = {0, 4, &moving, {0}};
    CollisionGroup group = {0, 0, NULL, &part, 1, box};
    expected = first;
    test_sphere_nodes(&target, &query);
    assert(hits == 1);
    leaf.mask = 2;
    test_sphere_nodes(&target, &query);
    assert(hits == 1);
    leaf.mask = 4;
    task_used[QUERY_ID] = 1;
    test_sphere_nodes(&target, &query);
    assert(hits == 1);
    task_used[QUERY_ID] = 0;
    target.shape = &group;
    test_sphere_group(&target, &query);
    assert(hits == 2);
    moving.current_vertex_buffer = 1;
    expected = second;
    test_sphere_group(&target, &query);
    assert(hits == 3);
    sphere.bounds.center.x = 2.01F;
    test_sphere_group(&target, &query);
    assert(hits == 3);
}

float vector_dot(Vec3 *a, Vec3 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

#define POINTS 10

static void test_regions(ConvexVolume *cubes)
{
    TriggerRegion pair[2] = {{.bounds = cubes[0]}, {.bounds = cubes[1]}};
    TriggerRegion overlap[2] = {{.bounds = cubes[1]}, {.bounds = cubes[1]}};
    RegionList pair_list = {pair, 2}, overlap_list = {overlap, 2};
    TriggerRegion *results[POINTS], *invalid = pair;
    Vec3 point = {0};
    unsigned i;

    reset_regions();
    register_regions(&pair_list);
    register_regions(&overlap_list);
    query_region(NULL, &invalid);
    query_region(&point, NULL);
    assert(invalid == pair);
    for (i = 0; i < POINTS; ++i) {
        point.x = (float)i;
        results[i] = pair;
        query_region(&point, &results[i]);
        assert(!results[i]);
    }
    check_regions();
    for (i = 0; i < POINTS; ++i) {
        assert(results[i] == (i <= 1             ? overlap + 1
                              : i >= 3 && i <= 5 ? pair
                                                 : NULL));
    }

    reset_regions();
    point.x = 0;
    query_region(&point, results);
    check_regions();
    assert(!results[0]);
    results[1] = NULL;
    register_regions(&pair_list);
    check_regions();
    assert(results[0] == pair + 1 && !results[1]);
    reset_regions();
}

static void test_volumes(void)
{
    Bounds box = {{-1, -1, -1}, {1, 1, 1}};
    Vec3 point = {1, 1, -1};
    Vec3 axes[] = {{1, 0, 0},  {-1, 0, 0}, {0, 1, 0},
                   {0, -1, 0}, {0, 0, 1},  {0, 0, -1}};
    ConvexVolume cubes[2];
    TriggerStep step = {.volumes = cubes,
                        .volume_count = 2,
                        .fail_volumes = cubes,
                        .fail_volume_count = 1};
    unsigned i;
    for (i = 0; i < 6; ++i) {
        cubes[0].faces[i] = cubes[1].faces[i] = axes[i];
        cubes[0].faces[6 + i] = cubes[1].faces[6 + i] = axes[i];
        cubes[0].faces[i].x += 4;
    }
    test_regions(cubes);
    assert(in_bounds(&point, &box) && in_step_volumes(&point, &step));
    assert(!in_fail_volumes(&point, &step));
    point.z = -1.01F;
    assert(!in_bounds(&point, &box) && !in_step_volumes(&point, &step));
    point = (Vec3){5, 0, 0};
    assert(in_fail_volumes(&point, &step));
    assert(!in_step_volumes(NULL, &step) && !in_fail_volumes(&point, NULL));
    step.volume_count = 0;
    assert(!in_step_volumes(&point, &step));
}

/* a box's face planes cut space into 27 regions, below, inside or above
 * the box on each axis */
#define BOX_REGIONS 27

static Vec3 endpoint(int region)
{
    return (Vec3){(region % 3 - 1) * 2, (region / 3 % 3 - 1) * 2,
                  (region / 9 - 1) * 2};
}

/* segment_overlaps rejects a segment exactly when both its ends lie beyond
 * the same face */
static void test_segment_bounds(void)
{
    Bounds box = {{-1, -1, -1}, {1, 1, 1}};
    int i, j;
    for (i = 0; i < BOX_REGIONS; ++i) {
        for (j = 0; j < BOX_REGIONS; ++j) {
            Vec3 a = endpoint(i), b = endpoint(j);
            int reject = a.x * b.x > 0 || a.y * b.y > 0 || a.z * b.z > 0;
            assert(segment_overlaps(&a, &b, &box) == !reject);
        }
    }
}

int main(void)
{
    CapsuleBounds capsule = {{1, 2, 3}, {1, 8, 3}, 1};
    BoundingSphere sphere;
    Bounds box = {{0, 0, 0}, {1, 1, 1}};
    BoxPlace region;
    Vec3 point = {-1, 1, 2};
    test_segment_bounds();
    test_volumes();
    test_blocks();
    test_pairs();
    test_tree();
    bound_capsule(&capsule, &sphere);
    assert(sphere.center.y == 5 && sphere.radius == 4);
    classify_point(&point, &box, &region);
    assert(region.x == 0 && region.y == 1 && region.z == 2);
    return 0;
}
