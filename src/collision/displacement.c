#include "collision/contact.h"

#define MIN_PROJECTED_AREA 0.1F

void triangle_displacement(Vec3 *out, Vec3 **tri, Vec3 **previous, Vec3 *point)
{
    float u, det, v, ax, ay, az, bx, by, bz, px, py, pz;

    if (!previous) {
        out->x = 0;
        out->y = 0;
        out->z = 0;
        return;
    }

    ax = tri[1]->x - tri[0]->x;
    ay = tri[1]->y - tri[0]->y;
    az = tri[1]->z - tri[0]->z;
    bx = tri[2]->x - tri[0]->x;
    by = tri[2]->y - tri[0]->y;
    bz = tri[2]->z - tri[0]->z;
    px = point->x - tri[0]->x;
    py = point->y - tri[0]->y;
    pz = point->z - tri[0]->z;
    /* u and v place point along tri's edges from tri[0]. the first of the XY,
     * XZ and YZ projections whose determinant exceeds MIN_PROJECTED_AREA in
     * magnitude solves them */
    det = ax * by - bx * ay;
    if ((det < 0 ? -det : det) > MIN_PROJECTED_AREA) {
        u = (px * by - bx * py) / det;
        v = (ax * py - px * ay) / det;
    } else {
        det = ax * bz - bx * az;
        if ((det < 0 ? -det : det) > MIN_PROJECTED_AREA) {
            u = (px * bz - bx * pz) / det;
            v = (ax * pz - px * az) / det;
        } else {
            det = ay * bz - by * az;
            if ((det < 0 ? -det : det) > MIN_PROJECTED_AREA) {
                u = (py * bz - by * pz) / det;
                v = (ay * pz - py * az) / det;
            } else {
#ifdef NONMATCHING
                out->x = 0;
                out->y = 0;
                out->z = 0;
                return;
#else
                for (;;) {
                }
#endif
            }
        }
    }

    px = ((previous[1]->x - previous[0]->x) * u +
          (previous[2]->x - previous[0]->x) * v + previous[0]->x);
    py = ((previous[1]->y - previous[0]->y) * u +
          (previous[2]->y - previous[0]->y) * v + previous[0]->y);
    pz = ((previous[1]->z - previous[0]->z) * u +
          (previous[2]->z - previous[0]->z) * v + previous[0]->z);
    out->x = point->x - px;
    out->y = point->y - py;
    out->z = point->z - pz;
}
