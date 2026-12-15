#include <ninja.h>
#include <sg_xpt.h>

/* the distance between the lines a and b. njDistanceP2L or njDistanceP2P
 * measures it, so it is 0 where its square is below their SAME_POINT, 0.025.
 * for parallel lines, out_a gets a's point, and out_b the point of b nearest
 * it. each is set where it isn't null. for other lines, out_a and out_b get
 * the point of each line nearest the other. they are set only when neither is
 * null */
Float njDistanceL2L(NJS_LINE *a, NJS_LINE *b, NJS_POINT3 *out_a,
                    NJS_POINT3 *out_b)
{
    Float t;
    Float det;
    Float distance;

    if (njIsParalellL2L(a, b)) {
        NJS_POINT3 origin;
        if (out_a) {
            out_a->x = a->px;
            out_a->y = a->py;
            out_a->z = a->pz;
        }
        origin.x = a->px;
        origin.y = a->py;
        origin.z = a->pz;
        return njDistanceP2L(&origin, b, out_b);
    }

    /* first is the plane through a parallel to b. second is the plane through
     * b perpendicular to first. they meet in projected, b's projection onto
     * first, which crosses a at a's point nearest b */
    {
        NJS_PLANE first, second;
        NJS_LINE projected;
        Float threshold;
        NJS_POINT3 p, q;

        first.px = a->px;
        first.py = a->py;
        first.pz = a->pz;
        first.vx = a->vy * b->vz - a->vz * b->vy;
        first.vy = a->vz * b->vx - a->vx * b->vz;
        first.vz = a->vx * b->vy - a->vy * b->vx;
        t = 1.0F / njSqrt(first.vx * first.vx + first.vy * first.vy +
                          first.vz * first.vz);
        first.vx *= t;
        first.vy *= t;
        first.vz *= t;

        second.px = b->px;
        second.py = b->py;
        second.pz = b->pz;
        second.vx = first.vy * b->vz - first.vz * b->vy;
        second.vy = first.vz * b->vx - first.vx * b->vz;
        second.vz = first.vx * b->vy - first.vy * b->vx;
        t = 1.0F / njSqrt(second.vx * second.vx + second.vy * second.vy +
                          second.vz * second.vz);
        second.vx *= t;
        second.vy *= t;
        second.vz *= t;

        njDistancePL2PL(&first, &second, &projected);
        threshold = 0.025F;
        /* t puts p where a crosses projected. xy solves for t unless its
         * determinant is within threshold of 0, then yz likewise, then xz */
        if (njAbs(det = -(a->vx * projected.vy) + a->vy * projected.vx) >
            threshold) {
            t = (-((projected.px - a->px) * projected.vy) +
                 (projected.py - a->py) * projected.vx) /
                det;
        } else {
            det = -(a->vy * projected.vz) + a->vz * projected.vy;
            if (njAbs(det) > threshold) {
                t = (-((projected.py - a->py) * projected.vz) +
                     (projected.pz - a->pz) * projected.vy) /
                    det;
            } else {
                det = -(a->vx * projected.vz) + a->vz * projected.vx;
                t = (-((projected.px - a->px) * projected.vz) +
                     (projected.pz - a->pz) * projected.vx) /
                    det;
            }
        }

        p.x = a->px + a->vx * t;
        p.y = a->py + a->vy * t;
        p.z = a->pz + a->vz * t;
        njDistanceP2L(&p, b, &q);
        distance = njDistanceP2P(&p, &q);
        if (out_a && out_b) {
            njMemCopy4(out_a, &p, 3);
            njMemCopy4(out_b, &q, 3);
        }
        return distance;
    }
}
