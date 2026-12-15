#include "collision/query.h"

COLLISION_POOL(sphere, CollisionEntry, ENTRY_AT)

static inline void prepare_sphere(Sphere *shape)
{
    query_sphere = shape;
    sphere_bounds = &shape->bounds;
    sphere_radius = shape->bounds.radius;
    query_tag = shape->tag;
}

void test_sphere_nodes(CollisionEntry *target, CollisionEntry *query)
{
    query_id = query->id;
    query_hits = query->hits;
    if (!task_used[query_id]) {
        prepare_sphere(query->shape);
        sphere_nodes(target->shape);
    }
}

void test_sphere_group(CollisionEntry *target, CollisionEntry *query)
{
    query_id = query->id;
    query_hits = query->hits;
    if (!task_used[query_id]) {
        prepare_sphere(query->shape);
        sphere_group(target->shape);
    }
}

void test_sphere_special(void *data, CollisionEntry *query)
{
    query_id = query->id;
    query_hits = query->hits;
    if (!task_used[query_id]) {
        prepare_sphere(query->shape);
        sphere_special(data);
    }
}
