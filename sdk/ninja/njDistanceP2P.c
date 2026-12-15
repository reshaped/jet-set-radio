#include <ninja.h>
#include <sg_xpt.h>

#define SAME_POINT 0.025F

#ifdef NONMATCHING
#undef njDistanceP2P
Float njDistanceP2P(NJS_POINT3 *p1, NJS_POINT3 *p2)
{
    return zam_njDistanceP2P(p1, p2);
}
#else
Float njDistanceP2P(NJS_POINT3 *p1, NJS_POINT3 *p2)
{
    Float squared;
    squared = ((p1->x - p2->x) * (p1->x - p2->x)) +
              ((p1->y - p2->y) * (p1->y - p2->y)) +
              ((p1->z - p2->z) * (p1->z - p2->z));
    if (squared < SAME_POINT) {
        return 0;
    } else {
        return njSqrt(squared);
    }
}
#endif
