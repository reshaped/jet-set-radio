#include "collision/strip.h"

#pragma opt_common_subs off
void segment_face(Vec3 *vertices, Face *face)
{
    short *indices = face->indices;
    unsigned raw = face->flags;
    int count = raw & STRIP_TRIANGLE_COUNT;
    unsigned flags = raw & STRIP_FLAGS;
    Plane plane;
    Vec3 *tri[3];

    tri[0] = vec_at(vertices, indices[0]);
    tri[1] = vec_at(vertices, indices[1]);
    indices += 2;
    if (raw & STRIP_TWO_SIDED) {
        while (count > 0) {
            tri[2] = vec_at(vertices, *indices);
            ++indices;
            plane.point = *tri[0];
            triangle_normal_points(tri[0], tri[2], tri[1], &plane.normal);
            segment_triangle(&plane, tri, 0, flags);
            tri[0] = tri[1];
            tri[1] = tri[2];
            --count;
        }
    } else {
        while (count > 0) {
            tri[2] = vec_at(vertices, *indices);
            ++indices;
            plane.point = *tri[0];
            triangle_normal_points(tri[0], tri[1], tri[2], &plane.normal);
            if (flags & STRIP_WINDING) {
                if (vector_dot(segment_direction, &plane.normal) <= 0) {
                    segment_triangle(&plane, tri, 0, flags);
                }
            } else {
                if (vector_dot(segment_direction, &plane.normal) >= 0) {
                    segment_triangle(&plane, tri, 0, flags);
                }
            }
            flags ^= STRIP_WINDING;
            tri[0] = tri[1];
            tri[1] = tri[2];
            --count;
        }
    }
}

void segment_moving_face(Vec3 *vertices, Vec3 *previous, Face *face)
{
    short *indices = face->indices;
    unsigned raw = face->flags;
    int count = raw & STRIP_TRIANGLE_COUNT;
    unsigned flags = raw & STRIP_FLAGS;
    Plane plane;
    Vec3 *tri[3];
    Vec3 *old[3];

    tri[0] = vec_at(vertices, indices[0]);
    tri[1] = vec_at(vertices, indices[1]);
    old[0] = vec_at(previous, indices[0]);
    old[1] = vec_at(previous, indices[1]);
    indices += 2;
    if (raw & STRIP_TWO_SIDED) {
        while (count > 0) {
            tri[2] = vec_at(vertices, *indices);
            old[2] = vec_at(previous, *indices);
            ++indices;
            plane.point = *tri[0];
            triangle_normal_points(tri[0], tri[1], tri[2], &plane.normal);
            segment_triangle(&plane, tri, old, flags);
            tri[0] = tri[1];
            old[0] = old[1];
            tri[1] = tri[2];
            old[1] = old[2];
            --count;
        }
    } else {
        while (count > 0) {
            tri[2] = vec_at(vertices, *indices);
            old[2] = vec_at(previous, *indices);
            ++indices;
            plane.point = *tri[0];
            triangle_normal_points(tri[0], tri[1], tri[2], &plane.normal);
            if (flags & STRIP_WINDING) {
                if (vector_dot(segment_direction, &plane.normal) <= 0) {
                    segment_triangle(&plane, tri, old, flags);
                }
            } else {
                if (vector_dot(segment_direction, &plane.normal) >= 0) {
                    segment_triangle(&plane, tri, old, flags);
                }
            }
            flags ^= STRIP_WINDING;
            tri[0] = tri[1];
            old[0] = old[1];
            tri[1] = tri[2];
            old[1] = old[2];
            --count;
        }
    }
}
