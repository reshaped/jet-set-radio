#include "collision/bodies.h"

void test_pair(CollisionBody *target, CollisionBody *query)
{
    unsigned i, j;
    BodyPart *a, *b;

    if (task_used[query_id]) {
        return;
    }
    if (!(target->accepts & query->mask) && !(target->mask & query->accepts)) {
        return;
    }
    if (!njCollisionCheckSS(&target->bounds, &query->bounds)) {
        return;
    }

    a = target->parts;
    collision_tag = target->tag;
    for (i = 0; i < target->count; ++a, ++i) {
        if (!njCollisionCheckSS(&a->bounds, &query->bounds)) {
            continue;
        }

        b = query->parts;
        query_tag = query->tag;
        for (j = 0; j < query->count; ++b, ++j) {
            if (!njCollisionCheckSS(&a->bounds, &b->bounds)) {
                continue;
            }
            switch (a->type) {
            case SHAPE_NONE:
                break;
            case SHAPE_SPHERE:
                switch (b->type) {
                case SHAPE_NONE:
                    break;
                case SHAPE_SPHERE:
                    if (njCollisionCheckSS(a->shape, b->shape)) {
                        record_pair_hit(a, b);
                    }
                    break;
                case SHAPE_CAPSULE:
                    if (njCollisionCheckSC(a->shape, b->shape)) {
                        record_pair_hit(a, b);
                    }
                    break;
                case SHAPE_BOX:
                    if (njCollisionCheckBS(b->shape, a->shape)) {
                        record_pair_hit(a, b);
                    }
                    break;
                default:
                    for (;;) {
                    }
                }
                break;
            case SHAPE_CAPSULE:
                switch (b->type) {
                case SHAPE_NONE:
                    break;
                case SHAPE_SPHERE:
                    if (njCollisionCheckSC(b->shape, a->shape)) {
                        record_pair_hit(a, b);
                    }
                    break;
                case SHAPE_CAPSULE:
                    if (njCollisionCheckCC(a->shape, b->shape)) {
                        record_pair_hit(a, b);
                    }
                    break;
                case SHAPE_BOX:
                    if (njCollisionCheckBC(b->shape, a->shape)) {
                        record_pair_hit(a, b);
                    }
                    break;
                default:
                    for (;;) {
                    }
                }
                break;
            case SHAPE_BOX:
                switch (b->type) {
                case SHAPE_NONE:
                    break;
                case SHAPE_SPHERE:
                    if (njCollisionCheckBS(a->shape, b->shape)) {
                        record_pair_hit(a, b);
                    }
                    break;
                case SHAPE_CAPSULE:
                    if (njCollisionCheckBC(a->shape, b->shape)) {
                        record_pair_hit(a, b);
                    }
                    break;
                case SHAPE_BOX:
                    if (njCollisionCheckBB(a->shape, b->shape)) {
                        record_pair_hit(a, b);
                    }
                    break;
                default:
                    for (;;) {
                    }
                }
                break;
            default:
                for (;;) {
                }
            }
        }
    }
}
