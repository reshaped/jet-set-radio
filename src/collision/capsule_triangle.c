#pragma opt_common_subs off
#pragma opt_loop_invariants off
#pragma opt_strength_reduction off
#pragma opt_propagation off
#include "collision/contact.h"

/* the corners the loops count in tri, and the ends in capsule_points */
#define TRIANGLE_CORNERS 3
#define CAPSULE_ENDS 2
#define SHORT_AXIS_LENGTH 1

/* tri's and capsule_points' pointers at a byte offset: the loops step by
 * bytes */
#define VERTEX(off) (*(Vec3 **)((char *)tri + (off)))
#define ENDPOINT(off) (*(Vec3 **)((char *)capsule_points + (off)))

/* keep capsule_radius less d as depth where that is deeper, and mark the hit
 * found */
#define TAKE_DEPTH(d)                                                          \
    do {                                                                       \
        float penetration = capsule_radius - (d);                              \
        if (penetration > depth)                                               \
            depth = penetration;                                               \
        found = 1;                                                             \
    } while (0)

void capsule_triangle(Plane *plane, Vec3 **tri, Vec3 **previous)
{
    Vec3 *p;
    Vec3 point, projection[CAPSULE_ENDS], offset;
    float distance, depth, d0, d1;
    unsigned i, j;
    int found;
    unsigned endpoint, vertex, next, index;
    CapsuleHit *hit;

    if (plane->normal.x == 0 && plane->normal.y == 0 && plane->normal.z == 0) {
        return;
    }
    njDistanceP2PL(capsule_reference_point, plane, &point);
    difference(&offset, &point, capsule_reference_point);
    if (vector_dot(&offset, &plane->normal) >= 0) {
        return;
    }

    /* the original takes an axis of SHORT_AXIS_LENGTH or less as missing
     * plane, crossing or not. the port takes any crossing */
#ifdef NONMATCHING
    if (segment_plane(capsule_points[0], capsule_points[1], plane,
                      &projection[0])) {
#else
    if (vector_distance(capsule_points[0], capsule_points[1]) >
            SHORT_AXIS_LENGTH &&
        segment_plane(capsule_points[0], capsule_points[1], plane,
                      &projection[0])) {
#endif
        found = 0;
        depth = 0;
        if (inside_triangle(&projection[0], tri)) {
            depth = capsule_radius + endpoint_plane_distance(
                                         capsule_points, plane, &projection[0]);
            found = 1;
        }
        i = 0;
        vertex = i * sizeof(Vec3 *);
        do {
            next = ((i + 1) % TRIANGLE_CORNERS) * sizeof(Vec3 *);
            if (segments_near(VERTEX(vertex), VERTEX(next), capsule_points[0],
                              capsule_points[1], capsule_radius, &distance)) {
                TAKE_DEPTH(distance);
            }
            if (point_near_segment(VERTEX(vertex), capsule_points[0],
                                   capsule_points[1], capsule_radius,
                                   &distance)) {
                TAKE_DEPTH(distance);
            }
            j = 0;
            endpoint = j * sizeof(Vec3 *);
            do {
                if (point_near_segment(ENDPOINT(endpoint), VERTEX(vertex),
                                       VERTEX(next), capsule_radius,
                                       &distance)) {
                    TAKE_DEPTH(distance);
                }
                if (vector_distance(VERTEX(vertex), ENDPOINT(endpoint)) <
                    capsule_end_radius) {
                    TAKE_DEPTH(
                        vector_distance(VERTEX(vertex), ENDPOINT(endpoint)));
                }
                ++j;
                endpoint += sizeof(Vec3 *);
            } while (j < CAPSULE_ENDS);
            ++i;
            vertex += sizeof(Vec3 *);
        } while (i < TRIANGLE_CORNERS);
        if (found) {
            goto contact;
        }
    } else {
        unsigned end_offset, edge_end, edge_offset;

        d0 = njDistanceP2PL(capsule_points[0], plane, &projection[0]);
        d1 = njDistanceP2PL(capsule_points[1], plane, &projection[1]);
        if (d0 > capsule_radius && d1 > capsule_radius) {
            return;
        }
        found = 0;
        depth = 0;
        i = 0;
        edge_offset = i * sizeof(Vec3 *);
        do {
            j = 0;
            end_offset = j * sizeof(Vec3 *);
            next = ((i + 1) % TRIANGLE_CORNERS) * sizeof(Vec3 *);
            /* edge_end repeats next: the original's inner loop reads a copy */
            edge_end = next;
            do {
                if (vector_distance(VERTEX(edge_offset), ENDPOINT(end_offset)) <
                    capsule_end_radius) {
                    TAKE_DEPTH(vector_distance(VERTEX(edge_offset),
                                               ENDPOINT(end_offset)));
                }
                if (point_near_segment(ENDPOINT(end_offset),
                                       VERTEX(edge_offset), VERTEX(edge_end),
                                       capsule_radius, &distance)) {
                    TAKE_DEPTH(distance);
                }
                ++j;
                end_offset += sizeof(Vec3 *);
            } while (j < CAPSULE_ENDS);
            if (point_near_segment(VERTEX(edge_offset), capsule_points[0],
                                   capsule_points[1], capsule_radius,
                                   &distance)) {
                TAKE_DEPTH(distance);
            }
            if (segments_near(VERTEX(edge_offset), VERTEX(next),
                              capsule_points[0], capsule_points[1],
                              capsule_radius, &distance)) {
                TAKE_DEPTH(distance);
            }
            ++i;
            edge_offset += sizeof(Vec3 *);
        } while (i < TRIANGLE_CORNERS);
        i = 0;
        p = vec_at(projection, i);
        index = i * sizeof(Vec3 *);
        do {
            if (inside_triangle(p, tri) &&
                vector_distance(p, ENDPOINT(index)) < capsule_end_radius) {
                TAKE_DEPTH(vector_distance(p, ENDPOINT(index)));
            }
            ++p;
            ++i;
            index += sizeof(Vec3 *);
        } while (i < CAPSULE_ENDS);
        if (found) {
            goto contact;
        } else {
            return;
        }
    }

    return;

contact:
    hit = alloc_capsule_hits();
#ifdef NONMATCHING
    if (!hit) {
        return;
    }
#endif
    hit->point = point;
    hit->normal.x = plane->normal.x;
    hit->normal.y = plane->normal.y;
    hit->normal.z = plane->normal.z;
    njUnitVector(&hit->normal);
    hit->depth = depth;
    hit->plane = *plane;
    njUnitVector(&hit->plane.normal);
    triangle_displacement(&hit->displacement, tri, previous, &point);
    hit->vertices[0] = *tri[0];
    hit->vertices[1] = *tri[1];
    hit->vertices[2] = *tri[2];
    add_hits(HIT_CAPSULE, depth, hit, hit);
}
