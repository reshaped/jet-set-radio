#include "collision/contact.h"

void sphere_triangle(Plane *plane, Vec3 **tri, Vec3 **previous)
{
    Vec3 point;
    float distance;
    SphereHit *hit;

    if (plane->normal.x == 0 && plane->normal.y == 0 && plane->normal.z == 0) {
        return;
    }
    distance = njDistanceP2PL(&sphere_bounds->center, plane, &point);
    if (distance > sphere_bounds->radius) {
        return;
    }

    if (vector_distance(tri[0], &sphere_bounds->center) < sphere_radius ||
        vector_distance(tri[1], &sphere_bounds->center) < sphere_radius ||
        vector_distance(tri[2], &sphere_bounds->center) < sphere_radius ||
        edge_meets_sphere(tri[0], tri[1], sphere_bounds) ||
        edge_meets_sphere(tri[1], tri[2], sphere_bounds) ||
        edge_meets_sphere(tri[2], tri[0], sphere_bounds)) {
        goto contact;
    }
    CHECK_TRIANGLE(&point, tri, contact);
    return;

contact: {
    Vec3 offset;
    difference(&offset, &sphere_bounds->center, &point);
    if (vector_dot(&offset, &plane->normal) < 0) {
        return;
    }

    hit = alloc_sphere_hits();
#ifdef NONMATCHING
    if (!hit) {
        return;
    }
#endif
    hit->point = point;
    hit->plane = *plane;
    njUnitVector(&hit->plane.normal);
    triangle_displacement(&hit->displacement, tri, previous, &point);
    hit->vertices[0] = *tri[0];
    hit->vertices[1] = *tri[1];
    hit->vertices[2] = *tri[2];
    add_hits(HIT_SPHERE, distance, hit, hit);
}
}
