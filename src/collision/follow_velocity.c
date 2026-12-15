#include "collision/follow.h"
#ifdef NONMATCHING
#include "motion/math.h"
#include <float.h>
#include <math.h>

/* the port takes det as 0 within DET_EPSILONS * FLT_EPSILON times its six
 * products' summed magnitudes */
#define DET_EPSILONS 8.0F
#endif

/* the determinant of the matrix whose columns are a, b and c */
#define DET(a, b, c)                                                           \
    ((a).x * (b).y * (c).z - (a).x * (c).y * (b).z - (b).x * (a).y * (c).z +   \
     (b).x * (c).y * (a).z + (c).x * (a).y * (b).z - (c).x * (b).y * (a).z)

void compute_follow_velocity(Vec3 *velocity, Vec3 *point, FollowVolume *volume)
{
    Vec3 a = volume->axes[0];
    Vec3 b = volume->axes[1];
    Vec3 c = volume->axes[2];
    Vec3 delta;
    float det, x, y, z;
    Vec3 previous;

    delta.x = point->x - volume->position.x;
    delta.y = point->y - volume->position.y;
    delta.z = point->z - volume->position.z;
#ifdef NONMATCHING
    {
        float t0 = a.x * b.y * c.z;
        float t1 = a.x * c.y * b.z;
        float t2 = b.x * a.y * c.z;
        float t3 = b.x * c.y * a.z;
        float t4 = c.x * a.y * b.z;
        float t5 = c.x * b.y * a.z;
        float scale = fabsf(t0) + fabsf(t1) + fabsf(t2) + fabsf(t3) +
                      fabsf(t4) + fabsf(t5);
        det = t0 - t1 - t2 + t3 + t4 - t5;
        if (!finite_float(det) ||
            fabsf(det) <= DET_EPSILONS * FLT_EPSILON * scale) {
            velocity->x = 0;
            velocity->y = 0;
            velocity->z = 0;
            return;
        }
    }
#else
    det = DET(a, b, c);
    if (det == 0) {
        for (;;) {
        }
    }
#endif
    /* by Cramer's rule, x, y and z place point along the axes from position.
     * the same place in the placing before is previous */
    x = DET(delta, b, c) / det;
    y = DET(a, delta, c) / det;
    z = DET(a, b, delta) / det;
    previous.x = volume->previous.x + volume->previous_axes[0].x * x +
                 volume->previous_axes[1].x * y +
                 volume->previous_axes[2].x * z;
    previous.y = volume->previous.y + volume->previous_axes[0].y * x +
                 volume->previous_axes[1].y * y +
                 volume->previous_axes[2].y * z;
    previous.z = volume->previous.z + volume->previous_axes[0].z * x +
                 volume->previous_axes[1].z * y +
                 volume->previous_axes[2].z * z;
    velocity->x = point->x - previous.x;
    velocity->y = point->y - previous.y;
    velocity->z = point->z - previous.z;
}
