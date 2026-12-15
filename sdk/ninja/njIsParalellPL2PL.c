#include <ninja.h>
#include <sg_xpt.h>

/* the test takes the absolute cosine of the angle between the two planes'
 * normals. the planes are parallel where it is over this. the angle is then
 * under about 12.8 degrees, or over about 167.2 */
#define PARALLEL_COSINE 0.975F

Bool njIsParalellPL2PL(NJS_PLANE *a, NJS_PLANE *b)
{
    Float cosine = (a->vx * b->vx + a->vy * b->vy + a->vz * b->vz) /
                   (njSqrt(a->vx * a->vx + a->vy * a->vy + a->vz * a->vz) *
                    njSqrt(b->vx * b->vx + b->vy * b->vy + b->vz * b->vz));
    return njAbs(cosine) > PARALLEL_COSINE;
}
