#include <ninja.h>

/* a rect's four corners, in order around it */
typedef struct {
    NJS_POINT3 v[4];
} NJS_RECT;

#define TOLERANCE 0.025F
#define SQ(x) ((x) * (x))
#define DIST(x1, y1, x2, y2) njSqrt(SQ((x1) - (x2)) + SQ((y1) - (y2)))

/* the area of the triangle a, b, p. it is half of a to b's length times p's
 * distance from the line through them. where a and b are within TOLERANCE in
 * x, that line is the vertical through a */
Float _CalcTriArea(NJS_POINT2 *a, NJS_POINT2 *b, NJS_POINT2 *p)
{
    Float m, n, c, base, height, area;

    if (njAbs(a->x - b->x) < TOLERANCE) {
        m = 1.0F;
        n = 0.0F;
        c = -a->x;
    } else {
        m = b->y - a->y;
        n = -b->x + a->x;
        c = -a->x * m - a->y * n;
    }
    height = njAbs(m * p->x + n * p->y + c) / njSqrt(m * m + n * n);
    base = SQ(a->x - b->x) + SQ(a->y - b->y);
    base = njSqrt(base);
    area = base * height * 0.5F;
    return area;
}

#define TRI(a, b, c) _CalcTriArea(&(a), &(b), &(c))
#define AREA(r) (TRI(r[0], r[1], r[2]) + TRI(r[0], r[2], r[3]))
/* a point makes a triangle with each of a rect's four edges. it is in the
 * rect where their areas sum to less than this many times the rect's area */
#define AREA_SLACK 1.025F

/* 1 if a corner of the smaller of a and b is in the larger, else 0. a and b
 * are rects projected onto a plane. of two rects of one area, b is the
 * smaller */
Int _CheckAboutPlane(NJS_POINT2 *a, NJS_POINT2 *b)
{
    NJS_POINT2 *outer, *inner;
    Float areaA, areaB, area, sum;
    NJS_POINT2 *point;
    Int i;

    areaA = AREA(a);
    areaB = AREA(b);
    if (areaA < areaB) {
        inner = a;
        outer = b;
        area = areaB;
    } else {
        inner = b;
        outer = a;
        area = areaA;
    }
    for (i = 0; i < 4; ++i) {
        point = &inner[i];
        sum = TRI(*point, outer[0], outer[1]) +
              TRI(*point, outer[1], outer[2]) +
              TRI(*point, outer[2], outer[3]) + TRI(*point, outer[3], outer[0]);
        if (sum < area * AREA_SLACK) {
            return 1;
        }
    }
    return 0;
}

#define COPY(dst, src)                                                         \
    {                                                                          \
        (dst).x = (src).x;                                                     \
        (dst).y = (src).y;                                                     \
        (dst).z = (src).z;                                                     \
    }
#define AVERAGE(p, k)                                                          \
    (((p)->v[0].k + (p)->v[1].k + (p)->v[2].k + (p)->v[3].k) * 0.25F)
#define DIFFER(a, b) ((a) < (b) - TOLERANCE || (a) > (b) + TOLERANCE)

/* set hit to 1 if an edge of a crosses one of b in the X, Y plane. the
 * caller declares a, b, i, j, a0, a1, b0, b1, d1, d2 and length.
 *
 * two edges cross where their lines meet at a point on both. a point is on an
 * edge when d1 + d2 is at most length + 2 * TOLERANCE. d1 and d2 are its
 * distances to the edge's ends. an edge whose ends are within TOLERANCE in X is
 * vertical. two vertical edges, or two whose slopes are within TOLERANCE, never
 * cross */
#define CHECK_EDGES(X, Y, hit)                                                 \
    {                                                                          \
        NJS_POINT3 midpoint;                                                   \
        Int verticalA, verticalB, parallel;                                    \
        Int onA, onB;                                                          \
        Float ma, ca, xa, mb, cb, xb, px, py;                                  \
        COPY(a0, a->v[3]);                                                     \
        for (i = 0; i < 4; i++) {                                              \
            COPY(a1, a->v[i]);                                                 \
            if (DIFFER(a0.X, a1.X)) {                                          \
                ma = (a1.Y - a0.Y) / (a1.X - a0.X);                            \
                ca = -ma * a0.X + a0.Y;                                        \
                verticalA = 0;                                                 \
            } else {                                                           \
                xa = a0.X;                                                     \
                verticalA = 1;                                                 \
            }                                                                  \
            midpoint.X = (a0.X + a1.X) * 0.5F;                                 \
            midpoint.Y = (a0.Y + a1.Y) * 0.5F;                                 \
            COPY(b0, b->v[3]);                                                 \
            for (j = 0; j < 4; j++) {                                          \
                COPY(b1, b->v[j]);                                             \
                parallel = 0;                                                  \
                if (DIFFER(b0.X, b1.X)) {                                      \
                    mb = (b1.Y - b0.Y) / (b1.X - b0.X);                        \
                    cb = -mb * b0.X + b0.Y;                                    \
                    verticalB = 0;                                             \
                } else {                                                       \
                    xb = b0.X;                                                 \
                    verticalB = 1;                                             \
                }                                                              \
                if (!verticalA && !verticalB) {                                \
                    if (DIFFER(ma, mb)) {                                      \
                        px = (cb - ca) / (ma - mb);                            \
                        py = px * ma + ca;                                     \
                    } else {                                                   \
                        parallel = 1;                                          \
                    }                                                          \
                } else if (!verticalB) {                                       \
                    px = xa;                                                   \
                    py = mb * xa + cb;                                         \
                } else if (!verticalA) {                                       \
                    px = xb;                                                   \
                    py = xb * ma + ca;                                         \
                } else {                                                       \
                    parallel = 1;                                              \
                }                                                              \
                if (!parallel) {                                               \
                    onA = 0;                                                   \
                    onB = 0;                                                   \
                    d1 = DIST(a0.X, a0.Y, px, py);                             \
                    d2 = DIST(a1.X, a1.Y, px, py);                             \
                    length = DIST(a0.X, a0.Y, a1.X, a1.Y);                     \
                    if (length + TOLERANCE >= d1 + d2 - TOLERANCE)             \
                        onA = 1;                                               \
                    d1 = DIST(b0.X, b0.Y, px, py);                             \
                    d2 = DIST(b1.X, b1.Y, px, py);                             \
                    length = DIST(b0.X, b0.Y, b1.X, b1.Y);                     \
                    if (length + TOLERANCE >= d1 + d2 - TOLERANCE) {           \
                        onB = 1;                                               \
                    } else {                                                   \
                    }                                                          \
                    if (onA && onB) {                                          \
                        hit = 1;                                               \
                        break;                                                 \
                    }                                                          \
                }                                                              \
                COPY(b0, b1);                                                  \
            }                                                                  \
            if (hit)                                                           \
                break;                                                         \
            COPY(a0, a1);                                                      \
        }                                                                      \
    }

#define PROJECT(X, Y)                                                          \
    for (i = 0; i < 4; i++) {                                                  \
        ra[i].x = a->v[i].X;                                                   \
        ra[i].y = a->v[i].Y;                                                   \
        rb[i].x = b->v[i].X;                                                   \
        rb[i].y = b->v[i].Y;                                                   \
    }

/* 1 if the rects a and b overlap in all three projections, else 0. the
 * projections are on the xy, xz and yz planes. in a projection the rects
 * overlap if two of their edges cross. they also overlap if a corner of the
 * smaller is in the larger */
Int njCheckOverlappedRect(NJS_RECT *a, NJS_RECT *b)
{
    NJS_POINT3 a0, a1, b0, b1;
    NJS_POINT3 centerA, centerB;
    Int i, j;
    Int xy, xz, yz, inXY, inXZ, inYZ;
    Float d1, d2, length;

    /* three statements, not xy = xz = yz = 0. the chained assignment makes SHC
     * allocate d1 and d2 differently in all three projections */
    xy = 0;
    xz = 0;
    yz = 0;

    /* nothing reads the two centers, or the midpoint CHECK_EDGES takes of
     * each edge of a. the original computes them all the same */
    centerA.x = AVERAGE(a, x);
    centerA.y = AVERAGE(a, y);
    centerA.z = AVERAGE(a, z);
    centerB.x = AVERAGE(b, x);
    centerB.y = AVERAGE(b, y);
    centerB.z = AVERAGE(b, z);

    CHECK_EDGES(x, y, xy)
    CHECK_EDGES(x, z, xz)
    CHECK_EDGES(y, z, yz)

    {
        NJS_POINT2 ra[4], rb[4];
        PROJECT(x, y)
        inXY = _CheckAboutPlane(ra, rb);
        PROJECT(x, z)
        inXZ = _CheckAboutPlane(ra, rb);
        PROJECT(y, z)
        inYZ = _CheckAboutPlane(ra, rb);
    }
    if ((xy || inXY) && (xz || inXZ) && (yz || inYZ)) {
        return 1;
    }
    return 0;
}

#define INSIDE_YZ 1
#define INSIDE_XZ 2
#define INSIDE_XY 4

/* the planes in which _CheckAboutPlane finds a corner of one rect in the
 * other, as INSIDE_ bits */
Int njCheckInsideRect(NJS_RECT *a, NJS_RECT *b)
{
    NJS_POINT2 ra[4], rb[4];
    Int i;
    Int mask = 0;
    PROJECT(x, y)
    if (_CheckAboutPlane(ra, rb)) {
        mask |= INSIDE_XY;
    }
    PROJECT(x, z)
    if (_CheckAboutPlane(ra, rb)) {
        mask |= INSIDE_XZ;
    }
    PROJECT(y, z)
    if (_CheckAboutPlane(ra, rb)) {
        mask |= INSIDE_YZ;
    }

    return mask;
}
