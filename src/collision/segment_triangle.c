#include "collision/contact.h"

void segment_triangle(Plane *plane, Vec3 **tri, Vec3 **previous, unsigned flags)
{
    Vec3 point;
    Vec3 offsets[3];
    SegmentHit *hit;

    if (plane->normal.x == 0 && plane->normal.y == 0 && plane->normal.z == 0) {
        return;
    }
    if (njDistanceP2PL(&segment_bounds->center, plane, 0) >
        segment_bounds->radius) {
        return;
    }
    /* the query's start and the direction after it, read as a Line */
    if (njDistanceL2PL((Line *)segment_origin, plane, &point) != 0) {
        return;
    }

    offsets[0].x = point.x - segment_start->x;
    offsets[0].y = point.y - segment_start->y;
    offsets[0].z = point.z - segment_start->z;
    offsets[1].x = point.x - segment_end->x;
    offsets[1].y = point.y - segment_end->y;
    offsets[1].z = point.z - segment_end->z;
    if (vector_dot(&offsets[0], &offsets[1]) > 0) {
        return;
    }
    if (!point_in_triangle(tri, &point, plane)) {
        return;
    }

    hit = alloc_segment_hits();
#ifdef NONMATCHING
    if (!hit) {
        return;
    }
#endif
    hit->point = point;
    triangle_displacement(&hit->displacement, tri, previous, &point);
    hit->rotation = triangle_rotation(tri, previous);
    hit->plane = *plane;
    if (!(flags & STRIP_WINDING)) {
        hit->plane.normal.x *= -1;
        hit->plane.normal.y *= -1;
        hit->plane.normal.z *= -1;
    }
    njUnitVector(&hit->plane.normal);
    hit->vertices[0] = *tri[0];
    hit->vertices[1] = *tri[1];
    hit->vertices[2] = *tri[2];
    add_hits(HIT_SEGMENT, vector_distance(&point, segment_start), hit, hit);
}
