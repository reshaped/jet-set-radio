#include "collision/query.h"

int bounds_overlap(BoundingSphere *sphere, Bounds *box)
{
    if (sphere->center.x < box->min.x - sphere->radius) {
        return 0;
    }
    if (sphere->center.x > box->max.x + sphere->radius) {
        return 0;
    }
    if (sphere->center.z < box->min.z - sphere->radius) {
        return 0;
    }
    if (sphere->center.z > box->max.z + sphere->radius) {
        return 0;
    }
    if (sphere->center.y < box->min.y - sphere->radius) {
        return 0;
    }
    if (sphere->center.y > box->max.y + sphere->radius) {
        return 0;
    }
    return 1;
}
