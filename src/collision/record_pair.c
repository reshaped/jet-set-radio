#include "motion/vector.h"
#include "collision/bodies.h"

void record_pair_hit(BodyPart *a, BodyPart *b)
{
    PairHit *left, *right;
    Vec3 va, vb;
    float distance, speed_a, speed_b;

    distance = vector_distance(&a->position, &b->position);
    va.x = a->position.x - a->previous.x;
    va.y = a->position.y - a->previous.y;
    va.z = a->position.z - a->previous.z;
    if (va.x == 0 && va.y == 0 && va.z == 0) {
        speed_a = 0;
    } else {
        speed_a = njUnitVector(&va);
    }
    vb.x = b->position.x - b->previous.x;
    vb.y = b->position.y - b->previous.y;
    vb.z = b->position.z - b->previous.z;
    if (vb.x == 0 && vb.y == 0 && vb.z == 0) {
        speed_b = 0;
    } else {
        speed_b = njUnitVector(&vb);
    }

    left = alloc_pair_hits();
#ifdef NONMATCHING
    if (!left) {
        return;
    }
#endif
    left->direction = va;
    left->other_direction = vb;
    left->speed = speed_a;
    left->other_speed = speed_b;
    left->position = a->position;
    left->other_position = b->position;
    left->previous = a->previous;
    left->other_previous = b->previous;
    left->part = a->part;
    left->other_part = b->part;

    right = alloc_pair_hits();
#ifdef NONMATCHING
    if (!right) {
        return;
    }
#endif
    right->direction = vb;
    right->other_direction = va;
    right->speed = speed_b;
    right->other_speed = speed_a;
    right->position = b->position;
    right->other_position = a->position;
    right->previous = b->previous;
    right->other_previous = a->previous;
    right->part = b->part;
    right->other_part = a->part;
    add_hits(HIT_PAIR, distance, right, left);
}
