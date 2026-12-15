#include "runtime.h"
#include "motion/vector.h"
#include "object/route_guide.h"

typedef struct {
    Vec3 start, end;
} RouteLine;

/* set *point to where the lines through a and b meet in XZ, and return 1.
 * return 0 for lines it takes as parallel */
int intersect_route_lines(Vec3 *point, RouteLine *a, RouteLine *b);

/* whether cross products a, b and c have y of one sign. a zero y takes
 * either sign, so a point on an edge is in the triangle */
#define SAME_SIDE(a, b, c)                                                     \
    (((a).y >= 0 && (b).y >= 0 && (c).y >= 0) ||                               \
     ((a).y <= 0 && (b).y <= 0 && (c).y <= 0))

/* return 0 from the function unless value lies from a to b, either way
 * round, ends included */
#define CHECK_INTERVAL(value, a, b)                                            \
    do {                                                                       \
        if ((a) < (b)) {                                                       \
            if ((value) < (a) || (value) > (b))                                \
                return 0;                                                      \
        } else {                                                               \
            if ((value) < (b) || (value) > (a))                                \
                return 0;                                                      \
        }                                                                      \
    } while (0)

int inside_route_area(RoutePosition *position, Vec3 *points)
{
    Vec3 a, b, c, ab, bc, ca;

    if (points[0].y != points[1].y && (position->current.y < points[0].y ||
                                       position->current.y > points[1].y)) {
        return 0;
    }

    a = points[0];
    b = points[1];
    c = points[2];
    njSubVector(&a, &position->current);
    njSubVector(&b, &position->current);
    njSubVector(&c, &position->current);
    a.y = b.y = c.y = 0;
    vector_cross(&a, &b, &ab);
    vector_cross(&b, &c, &bc);
    vector_cross(&c, &a, &ca);
    if (SAME_SIDE(ab, bc, ca)) {
        return 1;
    }

    a = points[3];
    njSubVector(&a, &position->current);
    a.y = 0;
    vector_cross(&a, &b, &ab);
    vector_cross(&c, &a, &ca);
    if (SAME_SIDE(ab, bc, ca)) {
        return 1;
    }
    return 0;
}

int crossed_route_area(RoutePosition *position, Vec3 *points)
{
    RouteLine *line = (RouteLine *)points;
    Vec3 point;
    RouteLine motion;
    Vec3 boundary, travel, cross;

    if (line->start.y != line->end.y && (position->current.y < line->start.y ||
                                         position->current.y > line->end.y)) {
        return 0;
    }

    motion.start.x = position->previous.x;
    motion.start.z = position->previous.z;
    motion.end.x = position->current.x;
    motion.end.z = position->current.z;
    if (!intersect_route_lines(&point, &motion, line)) {
        return 0;
    }
    CHECK_INTERVAL(point.x, line->start.x, line->end.x);
    CHECK_INTERVAL(point.z, line->start.z, line->end.z);
    CHECK_INTERVAL(point.x, motion.start.x, motion.end.x);
    CHECK_INTERVAL(point.z, motion.start.z, motion.end.z);
    boundary.x = line->end.x - line->start.x;
    boundary.y = 0;
    boundary.z = line->end.z - line->start.z;
    travel.x = motion.end.x - motion.start.x;
    travel.y = 0;
    travel.z = motion.end.z - motion.start.z;
    vector_cross(&boundary, &travel, &cross);
    if (cross.y >= 0.0F) {
        return 1;
    }
    return 0;
}

int intersect_route_lines(Vec3 *point, RouteLine *a, RouteLine *b)
{
    float ma, mb, ax, bx, ca, cb;

    ax = a->end.x - a->start.x;
    if (ax == 0.0F) {
        point->x = a->start.x;
        ma = 0.0F;
    } else {
        ma = (a->end.z - a->start.z) / ax;
    }
    bx = b->end.x - b->start.x;
    if (bx == 0.0F) {
        point->x = b->start.x;
        mb = 0.0F;
    } else {
        mb = (b->end.z - b->start.z) / bx;
    }

    /* @bug the test takes lines whose slopes differ only in sign as parallel,
     * though they cross. it does the same with a line along Z, whose slope
     * reads as 0, and one along X */
    if (fabsf(ma) == fabsf(mb)) {
        return 0;
    }
    if (ax == 0.0F) {
        cb = b->start.z - mb * b->start.x;
        point->z = cb + mb * point->x;
    } else if (bx == 0.0F) {
        ca = a->start.z - ma * a->start.x;
        point->z = ca + ma * point->x;
    } else if (ma != 0.0F && mb != 0.0F) {
        ca = a->start.z - ma * a->start.x;
        cb = b->start.z - mb * b->start.x;
        point->x = (cb - ca) / (ma - mb);
        point->z = ma * point->x + ca;
    } else if (ma == 0.0F) {
        cb = b->start.z - mb * b->start.x;
        point->z = a->start.z;
        point->x = (point->z - cb) / mb;
    } else if (mb == 0.0F) {
        ca = a->start.z - ma * a->start.x;
        point->z = b->start.z;
        point->x = (point->z - ca) / ma;
    }
    return 1;
}
