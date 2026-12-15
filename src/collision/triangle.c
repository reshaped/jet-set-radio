#include "collision/contact.h"

int inside_triangle(Vec3 *point, Vec3 **tri)
{
    CHECK_TRIANGLE(point, tri, inside);
    return 0;
inside:
    return 1;
}

float endpoint_plane_distance(Vec3 **points, Plane *plane, Vec3 *origin)
{
    Vec3 offset;
    float distance[2];
    unsigned i = 0;
    do {
        distance[i] = njDistanceP2PL(points[i], plane, 0);
        offset.x = points[i]->x - origin->x;
        offset.y = points[i]->y - origin->y;
        offset.z = points[i]->z - origin->z;
        if (vector_dot(&offset, &plane->normal) <= 0) {
            break;
        }
        ++i;
    } while (i < 2);
    if (i >= 2) {
        return distance[0] > distance[1] ? distance[0] : distance[1];
    }
    return distance[i];
}
