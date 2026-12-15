#ifndef JGR_COLLISION_STRIP_H
#define JGR_COLLISION_STRIP_H

#include "motion/vector.h"
#include "collision/geometry.h"
#include "motion/motion.h"

/* a Face's STRIP_ flags. while STRIP_WINDING is set, triangle_normal_points
 * gives a triangle's front normal for tri[0], tri[1] and tri[2]. while it's
 * clear, it gives the front normal for tri[0], tri[2] and tri[1]. a face's
 * STRIP_WINDING is its first triangle's, and each triangle after flips it. a
 * segment meets a STRIP_TWO_SIDED strip's triangles from either side. the
 * sphere and capsule queries don't read that bit */
#define STRIP_TWO_SIDED 0x80000000U
#define STRIP_WINDING 0x40000000U

/* these test the query in hand with a mesh's faces whose mask shares a bit
 * with the query's. the moving ones read the current vertex buffer, and pass
 * the other as previous */
void segment_geometry(Geometry *geometry);
void segment_moving(MovingGeometry *geometry);
void sphere_geometry(Geometry *geometry);
void sphere_moving(MovingGeometry *geometry);
void capsule_geometry(Geometry *geometry);
void capsule_moving(MovingGeometry *geometry);
/* these test the query in hand with each triangle of face's strip, whose
 * indices count into vertices. the moving ones read each triangle's corners
 * in previous too, at the same indices. the segment ones skip a one-sided
 * strip's triangle whose front normal has a positive dot with
 * segment_direction. on a STRIP_TWO_SIDED strip they test every triangle, but
 * read each with the face's own winding. a hit there takes the back normal by
 * that winding from segment_face, and the front from segment_moving_face */
void segment_face(Vec3 *vertices, Face *face);
void segment_moving_face(Vec3 *vertices, Vec3 *previous, Face *face);
void sphere_face(Vec3 *vertices, Face *face);
void sphere_moving_face(Vec3 *vertices, Vec3 *previous, Face *face);
void capsule_face(Vec3 *vertices, Face *face);
void capsule_moving_face(Vec3 *vertices, Vec3 *previous, Face *face);
/* these test the query in hand with tri, and add a hit where they meet.
 * plane passes through tri. previous holds tri's corners in the pose before,
 * or is null for a static mesh. segment_triangle's hit takes plane's normal,
 * negated where flags' STRIP_WINDING is clear. the other two take plane's
 * normal as tri's front. sphere_triangle adds no hit where the sphere's center
 * lies behind plane. its hit's point can lie outside tri where the sphere
 * meets only a corner or an edge. capsule_triangle adds no hit where the
 * reference point lies on or behind plane. its hit's point is the reference
 * point's projection on plane. its depth is the deepest the tests find. a
 * distance d within the radius gives capsule_radius - d. an axis that crosses
 * plane inside tri gives capsule_radius plus endpoint_plane_distance from the
 * crossing */
void segment_triangle(Plane *plane, Vec3 **tri, Vec3 **previous,
                      unsigned flags);
void sphere_triangle(Plane *plane, Vec3 **tri, Vec3 **previous);
void capsule_triangle(Plane *plane, Vec3 **tri, Vec3 **previous);

static inline void front_plane(Plane *plane, Vec3 **tri, unsigned flags)
{
    Vec3 *normal = &plane->normal;
    if (flags & STRIP_WINDING) {
        plane->point = *tri[0];
        triangle_normal_points(tri[0], tri[1], tri[2], normal);
    } else {
        plane->point = *tri[0];
        triangle_normal_points(tri[0], tri[2], tri[1], normal);
    }
}

/* define shape##_face and shape##_moving_face for the sphere and capsule
 * queries. segment_strip.c spells out the segment's, which read
 * STRIP_TWO_SIDED and segment_direction */
#define COLLISION_STRIP(shape)                                                 \
    void shape##_face(Vec3 *vertices, Face *face)                              \
    {                                                                          \
        short *indices = face->indices;                                        \
        int count = face->flags & STRIP_TRIANGLE_COUNT;                        \
        unsigned flags = face->flags & STRIP_FLAGS;                            \
        Plane plane;                                                           \
        Vec3 *tri[3];                                                          \
                                                                               \
        tri[0] = vec_at(vertices, indices[0]);                                 \
        tri[1] = vec_at(vertices, indices[1]);                                 \
        indices += 2;                                                          \
        while (count > 0) {                                                    \
            tri[2] = vec_at(vertices, *indices);                               \
            ++indices;                                                         \
            front_plane(&plane, tri, flags);                                   \
            flags ^= STRIP_WINDING;                                            \
            shape##_triangle(&plane, tri, 0);                                  \
            tri[0] = tri[1];                                                   \
            tri[1] = tri[2];                                                   \
            --count;                                                           \
        }                                                                      \
    }                                                                          \
                                                                               \
    void shape##_moving_face(Vec3 *vertices, Vec3 *previous, Face *face)       \
    {                                                                          \
        short *indices = face->indices;                                        \
        int count = face->flags & STRIP_TRIANGLE_COUNT;                        \
        unsigned flags = face->flags & STRIP_FLAGS;                            \
        Plane plane;                                                           \
        Vec3 *tri[3];                                                          \
        Vec3 *old[3];                                                          \
                                                                               \
        tri[0] = vec_at(vertices, indices[0]);                                 \
        tri[1] = vec_at(vertices, indices[1]);                                 \
        old[0] = vec_at(previous, indices[0]);                                 \
        old[1] = vec_at(previous, indices[1]);                                 \
        indices += 2;                                                          \
        while (count > 0) {                                                    \
            tri[2] = vec_at(vertices, *indices);                               \
            old[2] = vec_at(previous, *indices);                               \
            ++indices;                                                         \
            front_plane(&plane, tri, flags);                                   \
            flags ^= STRIP_WINDING;                                            \
            shape##_triangle(&plane, tri, old);                                \
            tri[0] = tri[1];                                                   \
            old[0] = old[1];                                                   \
            tri[1] = tri[2];                                                   \
            old[1] = old[2];                                                   \
            --count;                                                           \
        }                                                                      \
    }

#endif
