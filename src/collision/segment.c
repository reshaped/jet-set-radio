#include "collision/query.h"

COLLISION_POOL(segment, CollisionEntry, ENTRY_AT)

static inline void prepare_segment(Segment *shape)
{
    query_segment = shape;
    segment_origin = &shape->start;
    segment_start = &shape->start;
    segment_bounds = &shape->bounds;
    segment_direction = &shape->direction;
    segment_end = &shape->end;
    query_tag = shape->tag;
}

void test_segment_nodes(CollisionEntry *target, CollisionEntry *query)
{
    query_id = query->id;
    query_hits = query->hits;
    if (!task_used[query_id]) {
        prepare_segment(query->shape);
        segment_nodes(target->shape);
    }
}

void test_segment_group(CollisionEntry *target, CollisionEntry *query)
{
    query_id = query->id;
    query_hits = query->hits;
    if (!task_used[query_id]) {
        prepare_segment(query->shape);
        segment_group(target->shape);
    }
}

void test_segment_special(void *data, CollisionEntry *query)
{
    query_id = query->id;
    query_hits = query->hits;
    if (!task_used[query_id]) {
        prepare_segment(query->shape);
        segment_special(data);
    }
}
