#include <ninja.h>
#include <sg_xpt.h>

Int njCheckBBox(NJS_POINT3 *min_h1, NJS_POINT3 *max_h1, NJS_POINT3 *min_h2,
                NJS_POINT3 *max_h2)
{
    Float lo;
    Float hi;
    Int x;
    Int y;
    Int z;

    /* on each axis, lo to hi is the span that holds both boxes. the boxes
     * overlap on that axis if their sizes sum to more than the span */
    lo = min_h1->x < min_h2->x ? min_h1->x : min_h2->x;
    hi = max_h1->x > max_h2->x ? max_h1->x : max_h2->x;
    x = max_h1->x - min_h1->x + max_h2->x - min_h2->x > hi - lo ? 1 : 0;
    lo = min_h1->y < min_h2->y ? min_h1->y : min_h2->y;
    hi = max_h1->y > max_h2->y ? max_h1->y : max_h2->y;
    y = max_h1->y - min_h1->y + max_h2->y - min_h2->y > hi - lo ? 1 : 0;
    lo = min_h1->z < min_h2->z ? min_h1->z : min_h2->z;
    hi = max_h1->z > max_h2->z ? max_h1->z : max_h2->z;
    z = max_h1->z - min_h1->z + max_h2->z - min_h2->z > hi - lo;
    return x & y & z;
}
