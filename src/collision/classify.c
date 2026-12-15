#include "motion/vector.h"
#include "collision/query.h"

void bound_capsule(CapsuleBounds *capsule, BoundingSphere *sphere)
{
    sphere->center.x = (capsule->a.x + capsule->b.x) * 0.5F;
    sphere->center.y = (capsule->a.y + capsule->b.y) * 0.5F;
    sphere->center.z = (capsule->a.z + capsule->b.z) * 0.5F;
    sphere->radius =
        capsule->radius + vector_distance(&capsule->a, &capsule->b) * 0.5F;
}

void classify_point(Vec3 *point, Bounds *box, BoxPlace *place)
{
    if (point->x < box->min.x) {
        place->x = BOX_BELOW;
    } else if (point->x > box->max.x) {
        place->x = BOX_ABOVE;
    } else {
        place->x = BOX_INSIDE;
    }
    if (point->y < box->min.y) {
        place->y = BOX_BELOW;
    } else if (point->y > box->max.y) {
        place->y = BOX_ABOVE;
    } else {
        place->y = BOX_INSIDE;
    }
    if (point->z < box->min.z) {
        place->z = BOX_BELOW;
    } else if (point->z > box->max.z) {
        place->z = BOX_ABOVE;
    } else {
        place->z = BOX_INSIDE;
    }
}
