#include "collision/query.h"

/* a point's places on two axes make a pair, numbered PLACE_ROW(first) +
 * second. reject_places has a row for one end's pair, and in it a bit for
 * the other end's. a set bit means both ends lie beyond one face on one of
 * the two axes. the segment then misses the box */
static const unsigned reject_places[] = {~0x1b0U, ~0x1f8U, ~0x0d8U, ~0x1b6U, 0,
                                         ~0x0dbU, ~0x036U, ~0x03fU, ~0x01bU};

/* n times the three places of an axis */
#define PLACE_ROW(n) (((n) << 1) + (unsigned)(n))

int segment_overlaps(Vec3 *start, Vec3 *end, Bounds *bounds)
{
    BoxPlace a, b;
    unsigned bz, bx, az, ax;
    classify_point(start, bounds, &a);
    classify_point(end, bounds, &b);
    bz = b.z;
    bx = b.x;
    az = a.z;
    ax = a.x;
    if (reject_places[PLACE_ROW(ax) + az] & (1U << (PLACE_ROW(bx) + bz))) {
        return 0;
    }
    if (reject_places[PLACE_ROW(a.y) + ax] & (1U << (PLACE_ROW(b.y) + bx))) {
        return 0;
    }
    if (reject_places[PLACE_ROW(az) + a.y] & (1U << (PLACE_ROW(bz) + b.y))) {
        return 0;
    }
    return 1;
}
