#include "motion/vector.h"
#include "collision/body_model.h"

/* 1 / BOX_CORNERS, which scales the corners' sum to their mean */
#define CORNER_WEIGHT 0.125F

#pragma opt_propagation off
void bound_corners(Vec3 *corners, BoundingSphere *sphere)
{
    unsigned i;
    Vec3 *point, *corner;
    float radius;

    sphere->center.x = 0;
    sphere->center.y = 0;
    sphere->center.z = 0;
    i = 0;
    point = vec_at(corners, i);
    do {
        njAddVector(&sphere->center, point);
        ++i;
        ++point;
    } while (i < BOX_CORNERS);
    sphere->center.x *= CORNER_WEIGHT;
    sphere->center.y *= CORNER_WEIGHT;
    sphere->center.z *= CORNER_WEIGHT;
    sphere->radius = 0;
    i = 0;
    corner = vec_at(corners, i);
    do {
        radius = vector_distance(&sphere->center, corner);
        if (radius > sphere->radius) {
            sphere->radius = radius;
        }
        ++i;
        ++corner;
    } while (i < BOX_CORNERS);
}
