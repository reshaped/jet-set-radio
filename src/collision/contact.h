#ifndef JGR_CONTACT_H
#define JGR_CONTACT_H

#include "motion/vector.h"
#include "collision/strip.h"

/* the data of HIT_CAPSULE, HIT_SPHERE and HIT_SEGMENT hits on a triangle. in
 * each, plane is the triangle's, with its normal at unit length, and vertices
 * are its corners. point lies on plane, and displacement is
 * triangle_displacement's for it. a CapsuleHit's point is the reference
 * point's projection, and its normal repeats plane.normal. its depth is also
 * the hit's distance, as strip.h's capsule_triangle defines it */
struct CapsuleHit {
    Vec3 point, normal;
    float depth;
    Plane plane;
    Vec3 displacement;
    Vec3 vertices[3];
};

/* point is the center's projection. the hit's distance is the center's from
 * plane */
struct SphereHit {
    Vec3 point;
    Plane plane;
    Vec3 displacement;
    Vec3 vertices[3];
};

/* point is where the segment crosses plane, and the hit's distance is the
 * point's from the segment's start. rotation is triangle_rotation's */
struct SegmentHit {
    Vec3 point;
    Plane plane;
    Vec3 displacement;
    int rotation;
    Vec3 vertices[3];
};

/* *out gets point less the spot on previous at point's place on tri. a null
 * previous gives zero. let n be the cross product of tri's edges from
 * tri[0]. where no component of n exceeds 0.1 in magnitude, the original
 * never returns and the port gives zero */
void triangle_displacement(Vec3 *out, Vec3 **tri, Vec3 **previous, Vec3 *point);
/* return the turn in yaw from previous to tri by the short arc, in 1/65536
 * turns. a null previous gives 0. a triangle's yaw is that of the line from the
 * middle of tri[1] and tri[2] to tri[0] */
int triangle_rotation(Vec3 **tri, Vec3 **previous);
float njDistanceP2PL(Vec3 *point, Plane *plane, Vec3 *projection);
float njDistanceL2PL(Line *line, Plane *plane, Vec3 *intersection);

/* these measure to the unbounded line along direction through origin. a
 * test of an edge checks the nearest point against the edge's ends itself */
float njDistanceP2L(Vec3 *point, Line *line, Vec3 *projection);
float njDistanceL2L(Line *a, Line *b, Vec3 *point_a, Vec3 *point_b);

/* 1 when point lies in tri or on an edge, by CHECK_TRIANGLE, else 0 */
int inside_triangle(Vec3 *point, Vec3 **tri);
/* return the plane distance of the first of points that lies behind origin.
 * where neither does, it returns the larger of the two. a point is behind
 * origin when the normal's dot with its offset from origin is 0 or less */
float endpoint_plane_distance(Vec3 **points, Plane *plane, Vec3 *origin);
/* the next three return 0 for a zero-length segment from start to end.
 * segments_near also returns 0 for one from other_start to other_end.
 * segment_plane returns 1 when njDistanceL2PL finds the segment's line meeting
 * plane at an end or between them. *point gets where */
int segment_plane(Vec3 *start, Vec3 *end, Plane *plane, Vec3 *point);
/* 1 when point lies within radius of the segment's line, else 0. its nearest
 * point on the line must lie on the segment. *distance gets njDistanceP2L's
 * distance */
int point_near_segment(Vec3 *point, Vec3 *start, Vec3 *end, float radius,
                       float *distance);
/* 1 when the two segments' lines come within radius, else 0. each line's
 * nearest point must lie on its own segment. *distance gets njDistanceL2L's
 * distance */
int segments_near(Vec3 *start, Vec3 *end, Vec3 *other_start, Vec3 *other_end,
                  float radius, float *distance);
/* 1 when the line through start and end comes within sphere's radius of its
 * center, else 0. the line's nearest point must lie between start and end. an
 * end in the sphere alone doesn't count, so callers test the ends first.
 * start and end must differ */
int edge_meets_sphere(Vec3 *start, Vec3 *end, BoundingSphere *sphere);

/* jump to accepted when point lies in tri or on an edge. point must lie in
 * tri's plane */
#ifdef NONMATCHING
#define CHECK_TRIANGLE(point, tri, accepted)                                   \
    do {                                                                       \
        Vec3 offsets[3], normals[3];                                           \
        float a, b, c;                                                         \
        offsets[0].x = tri[0]->x - (point)->x;                                 \
        offsets[0].y = tri[0]->y - (point)->y;                                 \
        offsets[0].z = tri[0]->z - (point)->z;                                 \
        offsets[1].x = tri[1]->x - (point)->x;                                 \
        offsets[1].y = tri[1]->y - (point)->y;                                 \
        offsets[1].z = tri[1]->z - (point)->z;                                 \
        offsets[2].x = tri[2]->x - (point)->x;                                 \
        offsets[2].y = tri[2]->y - (point)->y;                                 \
        offsets[2].z = tri[2]->z - (point)->z;                                 \
        if (njOuterProduct(&offsets[1], &offsets[2], &normals[0]) == 0) {      \
            if (vector_dot(&offsets[1], &offsets[2]) <= 0)                     \
                goto accepted;                                                 \
            break;                                                             \
        }                                                                      \
        if (njOuterProduct(&offsets[2], &offsets[0], &normals[1]) == 0) {      \
            if (vector_dot(&offsets[2], &offsets[0]) <= 0)                     \
                goto accepted;                                                 \
            break;                                                             \
        }                                                                      \
        if (njOuterProduct(&offsets[0], &offsets[1], &normals[2]) == 0) {      \
            if (vector_dot(&offsets[0], &offsets[1]) <= 0)                     \
                goto accepted;                                                 \
            break;                                                             \
        }                                                                      \
        a = vector_dot(&normals[0], &normals[1]);                              \
        b = vector_dot(&normals[1], &normals[2]);                              \
        c = vector_dot(&normals[2], &normals[0]);                              \
        if (!(a > 0 || b > 0 || c > 0) || !(a < 0 || b < 0 || c < 0))          \
            goto accepted;                                                     \
    } while (0)
#else
/* @bug a point in line with an edge jumps to accepted past either end of the
 * edge too, since its cross product is also zero there */
#define CHECK_TRIANGLE(point, tri, accepted)                                   \
    do {                                                                       \
        Vec3 offsets[3], normals[3];                                           \
        float a, b, c;                                                         \
        offsets[0].x = tri[0]->x - (point)->x;                                 \
        offsets[0].y = tri[0]->y - (point)->y;                                 \
        offsets[0].z = tri[0]->z - (point)->z;                                 \
        offsets[1].x = tri[1]->x - (point)->x;                                 \
        offsets[1].y = tri[1]->y - (point)->y;                                 \
        offsets[1].z = tri[1]->z - (point)->z;                                 \
        offsets[2].x = tri[2]->x - (point)->x;                                 \
        offsets[2].y = tri[2]->y - (point)->y;                                 \
        offsets[2].z = tri[2]->z - (point)->z;                                 \
        if (njOuterProduct(&offsets[1], &offsets[2], &normals[0]) == 0)        \
            goto accepted;                                                     \
        if (njOuterProduct(&offsets[2], &offsets[0], &normals[1]) == 0)        \
            goto accepted;                                                     \
        if (njOuterProduct(&offsets[0], &offsets[1], &normals[2]) == 0)        \
            goto accepted;                                                     \
        a = vector_dot(&normals[0], &normals[1]);                              \
        b = vector_dot(&normals[1], &normals[2]);                              \
        c = vector_dot(&normals[2], &normals[0]);                              \
        if (!(a > 0 || b > 0 || c > 0) || !(a < 0 || b < 0 || c < 0))          \
            goto accepted;                                                     \
    } while (0)
#endif

static inline void make_line(Line *line, Vec3 *start, Vec3 *end)
{
    line->origin.x = start->x;
    line->origin.y = start->y;
    line->origin.z = start->z;
    line->direction.x = end->x - start->x;
    line->direction.y = end->y - start->y;
    line->direction.z = end->z - start->z;
}

#define DEGENERATE(line)                                                       \
    ((line).direction.x == 0 && (line).direction.y == 0 &&                     \
     (line).direction.z == 0)

static inline void difference(Vec3 *result, Vec3 *a, Vec3 *b)
{
    result->x = a->x - b->x;
    result->y = a->y - b->y;
    result->z = a->z - b->z;
}

#endif
