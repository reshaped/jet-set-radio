#include <ninja.h>
#include <sg_xpt.h>

#define SAME_POINT 0.025F

Float njDistanceP2L(NJS_POINT3 *p, NJS_LINE *l, NJS_POINT3 *cp)
{
    register Float squared;
    register Float t;

    t = ((l->vx * (p->x - l->px)) + (l->vy * (p->y - l->py)) +
         (l->vz * (p->z - l->pz))) /
        ((l->vx * l->vx) + (l->vy * l->vy) + (l->vz * l->vz));
    if (cp) {
        cp->x = (l->vx * t) + l->px;
        cp->y = (l->vy * t) + l->py;
        cp->z = (l->vz * t) + l->pz;
        squared = ((p->x - cp->x) * (p->x - cp->x)) +
                  ((p->y - cp->y) * (p->y - cp->y)) +
                  ((p->z - cp->z) * (p->z - cp->z));
    } else {
        squared =
            ((p->x - (l->vx * t) - l->px) * (p->x - (l->vx * t) - l->px)) +
            ((p->y - (l->vy * t) - l->py) * (p->y - (l->vy * t) - l->py)) +
            ((p->z - (l->vz * t) - l->pz) * (p->z - (l->vz * t) - l->pz));
    }
    if (squared < SAME_POINT) {
        return 0;
    } else {
        return njSqrt(squared);
    }
}
