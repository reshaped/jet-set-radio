#include <ninja.h>
#include <sg_xpt.h>

Float njDistanceL2PL(NJS_LINE *l, NJS_PLANE *pl, NJS_POINT3 *cp)
{
    NJS_POINT3 p;
    register Float d;
    register Float side;
    register Float slope;
    register Float t;

    /* a parallel line is as far from the plane as any point on the line */
    if (njIsParalellL2PL(l, pl)) {
        p.x = l->px;
        p.y = l->py;
        p.z = l->pz;
        return njDistanceP2PL(&p, pl, cp);
    }
    if (cp != NULL) {
        d = (-pl->vx * pl->px) - (pl->vy * pl->py) - (pl->vz * pl->pz);
        side = (pl->vx * l->px) + (pl->vy * l->py) + (pl->vz * l->pz) + d;
        slope = (pl->vx * l->vx) + (pl->vy * l->vy) + (pl->vz * l->vz);
        t = -side / slope;
        cp->x = (l->vx * t) + l->px;
        cp->y = (l->vy * t) + l->py;
        cp->z = (l->vz * t) + l->pz;
    }
    return 0.0F;
}
