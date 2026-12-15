#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include "collision/bodies.h"

int task_used[TASK_COUNT];
static int allocations, accepted, narrow_tests, fail_allocation;
static BodyPart a, b;
static CollisionBody left, right;

void *syMalloc(unsigned size)
{
    if (fail_allocation) {
        return NULL;
    }
    ++allocations;
    return malloc(size);
}

void syFree(void *ptr)
{
    --allocations;
    free(ptr);
}

float vector_distance(Vec3 *a, Vec3 *b)
{
    float x = a->x - b->x, y = a->y - b->y, z = a->z - b->z;
    return sqrtf(x * x + y * y + z * z);
}

float njUnitVector(Vec3 *v)
{
    Vec3 origin = {0};
    float length = vector_distance(v, &origin);
    assert(length > 0);
    v->x /= length;
    v->y /= length;
    v->z /= length;
    return length;
}

static int narrow(void *first, void *second, int type1, int type2)
{
    BodyPart *p = first == a.shape ? &a : &b;
    BodyPart *q = p == &a ? &b : &a;
    assert(first == p->shape && second == q->shape);
    assert(p->type == type1 && q->type == type2);
    ++narrow_tests;
    return accepted;
}

int njCollisionCheckSS(BoundingSphere *x, BoundingSphere *y)
{
    if (x == &left.bounds || x == &a.bounds) {
        return x->radius > 0 && y->radius > 0;
    }
    return narrow(x, y, SHAPE_SPHERE, SHAPE_SPHERE);
}

int njCollisionCheckSC(BoundingSphere *x, CapsuleBounds *y)
{
    return narrow(x, y, SHAPE_SPHERE, SHAPE_CAPSULE);
}

int njCollisionCheckBS(void *x, BoundingSphere *y)
{
    return narrow(x, y, SHAPE_BOX, SHAPE_SPHERE);
}

int njCollisionCheckCC(CapsuleBounds *x, CapsuleBounds *y)
{
    return narrow(x, y, SHAPE_CAPSULE, SHAPE_CAPSULE);
}

int njCollisionCheckBC(void *x, CapsuleBounds *y)
{
    return narrow(x, y, SHAPE_BOX, SHAPE_CAPSULE);
}

int njCollisionCheckBB(void *x, void *y)
{
    return narrow(x, y, SHAPE_BOX, SHAPE_BOX);
}

static void test_contacts(void)
{
    Hit *one = NULL, *two = NULL;
    PairHit *p, *q;
    CapsuleBounds shapes[2];
    CollisionEntry entries[2] = {{&left, &one, 11}, {&right, &two, 22}};
    int i, j;
    pair_entries[0] = entries;
    pair_count = 2;
    left.parts = &a;
    right.parts = &b;
    a.shape = &shapes[0];
    b.shape = &shapes[1];
    left.count = right.count = 1;
    left.bounds.radius = right.bounds.radius = a.bounds.radius =
        b.bounds.radius = 1;
    left.tag = 17;
    right.tag = 19;
    a.part = 10;
    b.part = 20;
    a.position.x = 3;
    a.position.y = 4;
    b.position.z = b.previous.z = 12;
    a.type = b.type = SHAPE_SPHERE;
    check_pair(entries, 0, 0);
    left.mask = right.accepts = 1;
    task_used[22] = 1;
    check_pair(entries, 0, 0);
    task_used[22] = 0;
    a.bounds.radius = 0;
    check_pair(entries, 0, 0);
    a.bounds.radius = 1;
    b.type = SHAPE_NONE;
    check_pair(entries, 0, 0);
    assert(!narrow_tests);
    for (i = SHAPE_SPHERE; i <= SHAPE_BOX; ++i) {
        for (j = SHAPE_SPHERE; j <= SHAPE_BOX; ++j) {
            a.type = i;
            b.type = j;
            check_pair(entries, 0, 0);
        }
    }
    assert(narrow_tests == 9 && !one && !two);
    accepted = 1;
    left.mask = 0;
    left.accepts = right.mask = 2;
    check_pair(entries, 0, 0);
    assert(one && two && one->type == HIT_PAIR && two->type == HIT_PAIR);
    assert(one->distance == 13 && two->distance == 13);
    assert(one->tag == 19 && two->tag == 17 && one->id == 22 && two->id == 11);
    p = one->data;
    q = two->data;
    assert(p->speed == 5 && p->other_speed == 0 && q->speed == 0 &&
           q->other_speed == 5);
    assert(p->direction.x == 0.6F && q->other_direction.y == 0.8F);
    assert(p->part == 10 && q->other_part == 10 && q->part == 20 &&
           p->other_part == 20);
    assert(p->other_previous.z == 12 && q->position.z == 12);

    query_hits = NULL;
    add_hits(1, 16, NULL, &a);
    add_hits(2, 2, NULL, &a);
    add_hits(3, 13, NULL, &b);
    assert(!two->next);
    assert(one->type == 2 && one->next->type == 4);
    assert(one->next->next->type == 3 && one->next->next->next->type == 1);
    assert(one->next->next->data == &b && !one->next->next->next->next);
    clear_hits();
    clear_pair_hits();
    pair_count = 0;
    pair_entries[0] = NULL;
}

void segment_nodes(CollisionNode *node)
{
    (void)node;
    assert(0);
}
void segment_group(CollisionGroup *group)
{
    (void)group;
    assert(0);
}
void segment_special(void *data)
{
    (void)data;
    assert(0);
}
void sphere_nodes(CollisionNode *node)
{
    (void)node;
    assert(0);
}
void sphere_group(CollisionGroup *group)
{
    (void)group;
    assert(0);
}
void sphere_special(void *data)
{
    (void)data;
    assert(0);
}

static CollisionNode node;
static CollisionGroup group;
static unsigned visits;

void capsule_nodes(CollisionNode *arg)
{
    assert(arg == &node);
    ++visits;
}

void capsule_group(CollisionGroup *arg)
{
    assert(arg == &group);
    ++visits;
}

void capsule_special(void *arg)
{
    assert(arg == special_target.shape);
    ++visits;
}

static void test_registration(void)
{
    Segment *line = create_segment(10);
    Sphere *sphere = create_sphere(11);
    Capsule *capsule = create_capsule(12);
    Vec3 start = {1, 2, 3}, end = {1, 8, 3}, reference = {0, 1, 0};
    Hit old, *hits = &old;

    CollisionEntry target = {0};
    CollisionEntry *query;

    register_segment(line, &start, &start, &hits, 3, 4);
    assert(!hits && !segment_count);
    register_segment(line, &start, &end, &hits, 3, 4);
    assert(line->tag == 10 && line->mask == 4 && line->direction.y == 1);
    assert(line->bounds.center.y == 5 && line->bounds.radius == 3);
    assert(segment_entries[0][0].hits == &hits &&
           segment_entries[0][0].id == 3);
    register_sphere(sphere, &line->bounds, NULL, 4, 2);
    assert(sphere->tag == 11 && sphere->mask == 2 &&
           sphere->bounds.radius == 3);
    register_capsule(capsule, &reference, &start, &end, 2, &hits, 5, 8);
    assert(capsule->tag == 12 && capsule->mask == 8 &&
           capsule->reference_point.y == 1);
    assert(capsule->bounds.center.y == 5 && capsule->bounds.radius == 5);
    register_special(&start, 6);
    assert(special_target.shape == &start && special_target.id == 6);
    query = capsule_entries[0];
    target.shape = &node;
    test_capsule_nodes(&target, query);
    assert(query_capsule == capsule && query_tag == 12 && query_hits == &hits &&
           query_id == 5);
    assert(capsule_reference_point == &capsule->reference_point &&
           capsule_bounds == &capsule->bounds);
    assert(capsule_points[0] == &capsule->first &&
           capsule_points[1] == &capsule->second);
    assert(capsule_radius == 2 && capsule_end_radius == 2 && visits == 1);
    target.shape = &group;
    test_capsule_group(&target, query);
    test_capsule_special(&start, query);
    assert(visits == 3);
    task_used[5] = 1;
    query_capsule = NULL;
    test_capsule_special(&start, query);
    assert(visits == 3 && query_capsule == NULL);
    clear_special();
    assert(!special_target.shape);
    clear_segment();
    free_segment(line);
    clear_sphere();
    free_sphere(sphere);
    clear_capsule();
    free_capsule(capsule);
}

#ifdef NONMATCHING
static void test_pool_limits(void)
{
    enum { CAPACITY = POOL_BLOCKS * POOL_ENTRIES - 1 };
    Sphere shape = {0};
    BoundingSphere bounds = {{1, 2, 3}, 2};
    Hit old, *hits = &old, *other = NULL;
    unsigned i;

    fail_allocation = 1;
    assert(!create_segment(1) && !create_sphere(2) && !create_capsule(3));
    register_sphere(&shape, &bounds, &hits, 1, 0);
    assert(!hits && !sphere_count && !sphere_entries[0]);
    fail_allocation = 0;

    hits = &old;
    register_sphere(NULL, &bounds, &hits, 1, 0);
    assert(!hits && !sphere_count);
    register_sphere(&shape, &bounds, &hits, -1, 0);
    register_sphere(&shape, &bounds, &hits, TASK_COUNT, 0);
    assert(!sphere_count);

    for (i = 0; i < CAPACITY; ++i) {
        register_sphere(&shape, &bounds, NULL, 1, 0);
    }
    hits = &old;
    register_sphere(&shape, &bounds, &hits, 2, 0);
    assert(!hits && sphere_block == POOL_BLOCKS - 1 &&
           sphere_count == POOL_ENTRIES - 1);
    assert(sphere_entries[sphere_block][sphere_count - 1].id == 1);
    clear_sphere();
    register_sphere(&shape, &bounds, NULL, 3, 0);
    assert(!sphere_block && sphere_count == 1 && sphere_entries[0][0].id == 3);
    clear_sphere();

    /* the loop leaves one free node. add_hits takes a node for each of its
     * two owners, so it links neither */
    for (i = 0; i < CAPACITY - 1; ++i) {
        assert(alloc_hits());
    }
    collision_hits = &hits;
    query_hits = &other;
    add_hits(1, 0, NULL, NULL);
    assert(!hits && !other);
    clear_hits();
    add_hits(1, 0, NULL, NULL);
    assert(hits && other);
    clear_hits();
    collision_hits = query_hits = NULL;
}
#endif

int main(void)
{
    test_contacts();
    test_registration();
#ifdef NONMATCHING
    test_pool_limits();
#endif
    assert(!allocations);
    return 0;
}
