#include "collision/contact.h"

int edge_meets_sphere(Vec3 *start, Vec3 *end, BoundingSphere *sphere)
{
    Line line;
    Vec3 b, a, projection;

    make_line(&line, start, end);
    if (njDistanceP2L(&sphere->center, &line, &projection) > sphere->radius) {
        return 0;
    }
    difference(&a, &projection, start);
    difference(&b, &projection, end);
    return vector_dot(&a, &b) <= 0;
}
