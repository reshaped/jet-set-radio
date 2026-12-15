#include "collision/query.h"

COLLISION_POOL(capsule, CollisionEntry, ENTRY_AT)

static inline void prepare_capsule(CollisionEntry *query)
{
    query_capsule = query->shape;
    capsule_reference_point = &query_capsule->reference_point;
    capsule_points[0] = &query_capsule->first;
    capsule_points[1] = &query_capsule->second;
    capsule_bounds = &query_capsule->bounds;
    capsule_radius = query_capsule->radius;
    capsule_end_radius = query_capsule->radius;
    query_tag = query_capsule->tag;
}

void test_capsule_nodes(CollisionEntry *target, CollisionEntry *query)
{
    query_id = query->id;
    query_hits = query->hits;
    if (!task_used[query_id]) {
        prepare_capsule(query);
        capsule_nodes(target->shape);
    }
}

void test_capsule_group(CollisionEntry *target, CollisionEntry *query)
{
    query_id = query->id;
    query_hits = query->hits;
    if (!task_used[query_id]) {
        prepare_capsule(query);
        capsule_group(target->shape);
    }
}

void test_capsule_special(void *data, CollisionEntry *query)
{
    query_id = query->id;
    query_hits = query->hits;
    if (!task_used[query_id]) {
        prepare_capsule(query);
        capsule_special(data);
    }
}
