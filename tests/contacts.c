#include <assert.h>
#include "collision/contact.h"

/* the distance stubs return these points and this distance, whatever the
 * segments' ends. the code under test must check the ends and the radius */
static Vec3 first, second;
static float separation;

float njDistanceL2L(Line *a, Line *b, Vec3 *p, Vec3 *q)
{
    assert(a->direction.x == 4 && b->direction.y == -6);
    *p = first;
    *q = second;
    return separation;
}

float njDistanceP2L(Vec3 *point, Line *line, Vec3 *projection)
{
    assert(point->y == 2 && line->origin.x == 1 && line->direction.x == 4);
    *projection = first;
    return separation;
}

float njDistanceL2PL(Line *line, Plane *plane, Vec3 *projection)
{
    assert(line->direction.x == 4 && plane->normal.x == 1);
    *projection = first;
    return separation;
}

float vector_dot(Vec3 *a, Vec3 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

static void extents(void)
{
    Vec3 a = {1, 0, 0}, b = {5, 0, 0}, c = {2, 3, 2}, d = {2, -3, 2}, p;
    Plane plane = {{2, 0, 0}, {1, 0, 0}};
    BoundingSphere ball = {{2, 2, 0}, 2};
    float distance = -1;

    first.x = 2;
    second = (Vec3){2, 0, 2};
    assert(segment_plane(&a, &b, &plane, &p) && p.x == 2);
    assert(!segment_plane(&a, &a, &plane, &p));
    separation = 2;
    assert(!segment_plane(&a, &b, &plane, &p));
    assert(!point_near_segment(&ball.center, &a, &a, 2, &distance) &&
           distance == -1);
    assert(!point_near_segment(&ball.center, &a, &b, 1, &distance) &&
           distance == 2);
    assert(point_near_segment(&ball.center, &a, &b, 2, &distance));
    assert(edge_meets_sphere(&a, &b, &ball));
    assert(!segments_near(&a, &b, &c, &c, 2, &distance));
    assert(!segments_near(&a, &b, &c, &d, 1, &distance));
    assert(segments_near(&a, &b, &c, &d, 2, &distance));
    second.y = -4;
    assert(!segments_near(&a, &b, &c, &d, 2, &distance));
    second.y = -3;
    first.x = 5;
    assert(segments_near(&a, &b, &c, &d, 2, &distance));
    first.x = 6;
    assert(!segments_near(&a, &b, &c, &d, 2, &distance));
    assert(!point_near_segment(&ball.center, &a, &b, 2, &distance));
    assert(!edge_meets_sphere(&a, &b, &ball));
    separation = 0;
    assert(!segment_plane(&a, &b, &plane, &p));
}

static void projections(void)
{
    Vec3 origin = {0}, x = {4, 0, 0}, y = {0, 4, 0}, z = {0, 0, 4};
    Vec3 a = {1, 1, 1}, b = {5, 1, 1}, c = {1, 9, 1}, delta;
    Vec3 *old[] = {&a, &b, &c}, *tri[] = {&origin, &x, &y};
    Vec3 point = {1, 2, 0};

    triangle_displacement(&delta, tri, old, &point);
    assert(delta.x == -1 && delta.y == -3 && delta.z == -1);
    tri[2] = &z;
    point = (Vec3){1, 0, 2};
    triangle_displacement(&delta, tri, old, &point);
    assert(delta.x == -1 && delta.y == -5 && delta.z == 1);
    tri[1] = &z;
    tri[2] = &y;
    point = (Vec3){0, 2, 1};
    triangle_displacement(&delta, tri, old, &point);
    assert(delta.x == -2 && delta.y == -3 && delta.z == 0);
    triangle_displacement(&delta, tri, 0, &point);
    assert(!delta.x && !delta.y && !delta.z);
}

int main(void)
{
    extents();
    projections();
    return 0;
}
