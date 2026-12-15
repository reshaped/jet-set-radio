#include <ninja.h>

void njGetSphereMinMax(NJS_SPHERE *sphere, NJS_POINT3 *min, NJS_POINT3 *max);

#define SQUARE(x) ((x) * (x))
#define DISTANCE(a, b)                                                         \
    njSqrt(SQUARE((a).x - (b).x) + SQUARE((a).y - (b).y) +                     \
           SQUARE((a).z - (b).z))

Int njCollisionCheckSC(NJS_SPHERE *sphere, NJS_CAPSULE *capsule)
{
    NJS_POINT3 min1, max1, min2, max2;
    NJS_VECTOR v;
    NJS_POINT3 p;
    Float t, distance, length, d1, d2;

    njGetSphereMinMax(sphere, &min1, &max1);
    njGetCapsuleMinMax(capsule, &min2, &max2);
    if (njCheckBBox(&min1, &max1, &min2, &max2)) {
        /* p is the sphere's center projected onto the line through the
         * capsule's axis */
        v.x = capsule->c1.x - capsule->c2.x;
        v.y = capsule->c1.y - capsule->c2.y;
        v.z = capsule->c1.z - capsule->c2.z;
        t = (v.x * (sphere->c.x - capsule->c1.x) +
             v.y * (sphere->c.y - capsule->c1.y) +
             v.z * (sphere->c.z - capsule->c1.z)) /
            (v.x * v.x + v.y * v.y + v.z * v.z);
        p.x = v.x * t + capsule->c1.x;
        p.y = v.y * t + capsule->c1.y;
        p.z = v.z * t + capsule->c1.z;
        distance = DISTANCE(p, sphere->c);
        if (sphere->r + capsule->r > distance) {
            length = DISTANCE(capsule->c1, capsule->c2);
            d1 = DISTANCE(p, capsule->c1);
            d2 = DISTANCE(p, capsule->c2);
            /* p is off the axis where its distances to the axis's ends sum
             * past length. the sphere must then touch the cap at the nearer
             * end */
            if (length < d1 + d2) {
                if (d2 > d1) {
                    distance = DISTANCE(sphere->c, capsule->c1);
                    if (sphere->r + capsule->r > distance) {
                        return 1;
                    }
                } else {
                    distance = DISTANCE(sphere->c, capsule->c2);
                    if (sphere->r + capsule->r > distance) {
                        return 1;
                    }
                }
            } else {
                return 1;
            }
        }
    }
    return 0;
}
