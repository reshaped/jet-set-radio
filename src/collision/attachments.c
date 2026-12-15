#include "motion/vector.h"
#include "collision/model.h"

#pragma opt_propagation off
void transform_attachments(Attachments *list)
{
    unsigned i;
    if (list && attachment_positions) {
        for (i = 0; i < list->count; ++i) {
            unsigned index = list->points[i].index;
            Vec3 *position = vec_at(attachment_positions, index);
            transform_point(&list->points[i].position, position);
        }
    }
}

void merge_spheres(BoundingSphere *a, BoundingSphere *b)
{
    float d, radius, t, rb;
    d = vector_distance(&a->center, &b->center);
    rb = b->radius;
    if (a->radius > d + rb) {
        return;
    }
    if (rb > d + a->radius) {
        *a = *b;
        return;
    }
#ifdef NONMATCHING
    /* @bug for two spheres with one center and one radius, d is 0 and the
     * original divides 0 by 0 below. the port keeps a, the same sphere as b */
    if (d <= 0.0F) {
        if (rb > a->radius) {
            *a = *b;
        }
        return;
    }
#endif
    radius = (rb + (d + a->radius)) * 0.5F;
    t = (radius - a->radius) / d;
    a->center.x = (b->center.x - a->center.x) * t + a->center.x;
    a->center.y = (b->center.y - a->center.y) * t + a->center.y;
    a->center.z = (b->center.z - a->center.z) * t + a->center.z;
    a->radius = radius;
}

void count_collision_parts(CollisionModel *node, unsigned *count)
{
    while (node) {
        ++*count;
        count_collision_parts(node->child, count);
        node = node->sibling;
    }
}
