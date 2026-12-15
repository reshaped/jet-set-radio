#include <ninja.h>
#include <sg_xpt.h>

/* the test takes the absolute cosine of the angle between the line and the
 * plane's normal. the line is parallel to the plane where it is under this.
 * the angle is then within about 1.4 degrees of a right angle */
#define PERPENDICULAR_COSINE 0.025F

Bool njIsParalellL2PL(NJS_LINE *a, NJS_PLANE *b)
{
    Float cosine = (a->vx * b->vx + a->vy * b->vy + a->vz * b->vz) /
                   (njSqrt(a->vx * a->vx + a->vy * a->vy + a->vz * a->vz) *
                    njSqrt(b->vx * b->vx + b->vy * b->vy + b->vz * b->vz));
    return njAbs(cosine) < PERPENDICULAR_COSINE;
}
