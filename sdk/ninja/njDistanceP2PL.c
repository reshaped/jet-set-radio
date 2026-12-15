#include <ninja.h>
#include <sg_xpt.h>

Float njDistanceP2PL(NJS_POINT3 *p, NJS_PLANE *pl, NJS_POINT3 *cp)
{
    register Float d;
    register Float side;
    register Float len2;
    register Float t;

    d = (-pl->vx * pl->px) - (pl->vy * pl->py) - (pl->vz * pl->pz);
    side = (pl->vx * p->x) + (pl->vy * p->y) + (pl->vz * p->z) + d;
    len2 = (pl->vx * pl->vx) + (pl->vy * pl->vy) + (pl->vz * pl->vz);
    if (cp) {
        t = -side / len2;
        cp->x = (pl->vx * t) + p->x;
        cp->y = (pl->vy * t) + p->y;
        cp->z = (pl->vz * t) + p->z;
    }
    return njAbs(side) * njInvertSqrt(len2);
}
