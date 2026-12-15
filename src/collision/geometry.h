#ifndef JGR_COLLISION_GEOMETRY_H
#define JGR_COLLISION_GEOMETRY_H

#include "collision/query.h"
#include "motion/vector.h"

typedef struct {
    Vec3 origin, direction;
} Line;
typedef struct {
    Vec3 point, normal;
} Plane;

/* 1 when a and b overlap or touch, else 0 */
int spheres_intersect(BoundingSphere *a, BoundingSphere *b);
/* distances, never negative, to the unbounded line along direction through
 * origin and to plane. projection, closest_a and closest_b may be null, and
 * otherwise get the nearest points. line_line_distance takes lines whose
 * directions' cosine exceeds 127/128 in magnitude as parallel, and measures
 * from a's origin */
float point_line_distance(Vec3 *point, Line *line, Vec3 *projection);
float point_plane_distance(Vec3 *point, Plane *plane, Vec3 *projection);
float line_line_distance(Line *a, Line *b, Vec3 *closest_a, Vec3 *closest_b);
/* a line whose direction has a dot under 1/128 in magnitude with the normal
 * is parallel. it returns its origin's distance, and a non-null projection
 * gets the origin's projection. any other line meets plane: it returns 0, and
 * a non-null projection gets the meeting point. the normal must not be zero */
float line_plane_distance(Line *line, Plane *plane, Vec3 *projection);
/* 1 when the cosine of a's and b's directions exceeds 127/128 in magnitude,
 * else 0. nothing calls lines_parallel */
int lines_parallel(Line *a, Line *b);
/* 1 when the dot of line's direction with plane's normal is under 1/128 in
 * magnitude, else 0. the dot is a cosine only for unit vectors. nothing calls
 * line_parallel_to_plane */
int line_parallel_to_plane(Line *line, Plane *plane);
/* normal gets (b - a) x (c - b), unnormalized. triangle_normal takes a, b and
 * c in a row at triangle, and nothing calls it */
void triangle_normal(Vec3 *triangle, Vec3 *normal);
void triangle_normal_points(Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *normal);
/* 1 when point lies in the triangle or quad of corners or on an edge, else 0.
 * the test drops the coordinate in which plane's normal is largest in
 * magnitude. nothing calls point_in_quad */
/* @bug where the normal's Z is largest, point_in_quad reads its first corner
 * as corners[1]'s x and y, and its second as corners[1]'s z and the float
 * after it. it never reads corners[0] */
int point_in_quad(Vec3 **corners, Vec3 *point, Plane *plane);
int point_in_triangle(Vec3 **corners, Vec3 *point, Plane *plane);
/* 1 when (a - point) . (b - point) is 0 or less, else 0. point then lies in
 * or on the sphere whose diameter is ab. nothing calls between_endpoints */
int between_endpoints(Vec3 *a, Vec3 *b, Vec3 *point);

#endif
