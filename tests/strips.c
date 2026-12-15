#include <assert.h>
#include <stddef.h>
#include "collision/strip.h"

/* the test strip's triangle count. each index after the first two adds one */
#define TRIANGLES 2

static Vec3 current[] = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}, {1, 1, 0}};
static Vec3 previous[4];
static Vec3 direction = {0, 0, 1};
Vec3 *segment_direction = &direction;
static unsigned visited, moving, flags;

float vector_dot(Vec3 *a, Vec3 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

void triangle_normal_points(Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *normal)
{
    *normal = (Vec3){
        0, 0, (b->x - a->x) * (c->y - a->y) - (b->y - a->y) * (c->x - a->x)};
}

static void visit(Plane *plane, Vec3 **tri, Vec3 **old)
{
    unsigned i;
    assert(visited < TRIANGLES);
    assert(plane->point.x == current[visited].x &&
           plane->point.y == current[visited].y);
    assert(!!old == moving);
    for (i = 0; i < 3; ++i) {
        assert(tri[i] == &current[i + visited]);
        if (old) {
            assert(old[i] == &previous[i + visited]);
        }
    }
    ++visited;
}

void sphere_triangle(Plane *plane, Vec3 **tri, Vec3 **old)
{
    assert(plane->normal.z == -1);
    visit(plane, tri, old);
}

void capsule_triangle(Plane *plane, Vec3 **tri, Vec3 **old)
{
    assert(plane->normal.z == 1);
    visit(plane, tri, old);
}

void segment_triangle(Plane *plane, Vec3 **tri, Vec3 **old, unsigned mode)
{
    float normal_z = visited ? -1 : 1;
    if (flags & STRIP_TWO_SIDED) {
        if (!moving) {
            normal_z = -normal_z;
        }
        assert(mode == flags);
    } else {
        assert(mode == (flags ^ (visited ? STRIP_WINDING : 0)));
    }
    assert(plane->normal.z == normal_z);
    visit(plane, tri, old);
}

int main(void)
{
    short indices[] = {0, 1, 2, 3};
    Face face = {.indices = indices};
    for (moving = 0; moving <= 1; ++moving) {
        face.flags = TRIANGLES;
        visited = 0;
        if (moving) {
            sphere_moving_face(current, previous, &face);
        } else {
            sphere_face(current, &face);
        }
        assert(visited == TRIANGLES);
        visited = 0;
        face.flags = STRIP_WINDING | TRIANGLES;
        if (moving) {
            capsule_moving_face(current, previous, &face);
        } else {
            capsule_face(current, &face);
        }
        assert(visited == TRIANGLES);
        for (flags = 0; flags < (STRIP_TWO_SIDED | STRIP_WINDING);
             flags += STRIP_WINDING) {
            face.flags = flags | TRIANGLES;
            visited = 0;
            if (moving) {
                segment_moving_face(current, previous, &face);
            } else {
                segment_face(current, &face);
            }
            /* the segment runs along +z. a one-sided strip that starts with
             * STRIP_WINDING turns both triangles away from the segment */
            assert(visited == (flags == STRIP_WINDING ? 0 : TRIANGLES));
        }
    }
    return 0;
}
