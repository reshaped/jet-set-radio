#include "motion/angles.h"
#include "motion/math.h"
#include "collision/contact.h"

int triangle_rotation(Vec3 **tri, Vec3 **previous)
{
    float old_x, old_z, x, z;
    Vec3 *old0, *old1, *old2, *v0, *v1, *v2;
    int a, b;
    if (!previous) {
        return 0;
    }

    v0 = tri[0];
    v1 = tri[1];
    v2 = tri[2];
    old0 = previous[0];
    old1 = previous[1];
    old2 = previous[2];
    x = (v1->x - v0->x) + (v2->x - v0->x);
    z = (v1->z - v0->z) + (v2->z - v0->z);
    old_x = (old1->x - old0->x) + (old2->x - old0->x);
    old_z = (old1->z - old0->z) + (old2->z - old0->z);
    a = game_angle(-old_x, -old_z);
    b = game_angle(-x, -z);
    return angle_delta(a, b);
}
