#include <ninja.h>

Float njDistanceL2L(NJS_LINE *a, NJS_LINE *b, NJS_POINT3 *out_a,
                    NJS_POINT3 *out_b);

#define SQUARE(a) ((a) * (a))
#define DIST2(a, b)                                                            \
    (SQUARE((a).x - (b).x) + SQUARE((a).y - (b).y) + SQUARE((a).z - (b).z))
#define DIST(a, b) njSqrt(DIST2(a, b))
#define COPY(p, q)                                                             \
    do {                                                                       \
        (p).x = (q).x;                                                         \
        (p).y = (q).y;                                                         \
        (p).z = (q).z;                                                         \
    } while (0)

/* two axes count as parallel where the cosine of their angle is outside
 * -PARALLEL_COSINE to PARALLEL_COSINE */
#define PARALLEL_COSINE 0.975F
#define EPSILON 0.025F

Int njCollisionCheckCC(NJS_CAPSULE *h1, NJS_CAPSULE *h2)
{
    NJS_POINT3 min1, max1, min2, max2;
    NJS_CAPSULE *a, *b;
    Float length1_squared, length2_squared, length_a, length_b;
    Float ax, ay, az, bx, by, bz;
    Float t, d, reach_squared, sum;

    njGetCapsuleMinMax(h1, &min1, &max1);
    njGetCapsuleMinMax(h2, &min2, &max2);
    if (njCheckBBox(&min1, &max1, &min2, &max2)) {
        /* a and b are h1 and h2 in the order that makes a's axis no longer
         * than b's */
        length1_squared = DIST2(h1->c1, h1->c2);
        length2_squared = DIST2(h2->c1, h2->c2);
        if (length1_squared <= length2_squared) {
            a = h1;
            b = h2;
            length_a = njSqrt(length1_squared);
            length_b = njSqrt(length2_squared);
        } else {
            a = h2;
            b = h1;
            length_a = njSqrt(length2_squared);
            length_b = njSqrt(length1_squared);
        }

        ax = a->c1.x - a->c2.x;
        ay = a->c1.y - a->c2.y;
        az = a->c1.z - a->c2.z;
        t = 1.0F / njSqrt(ax * ax + ay * ay + az * az);
        ax *= t;
        ay *= t;
        az *= t;
        bx = b->c1.x - b->c2.x;
        by = b->c1.y - b->c2.y;
        bz = b->c1.z - b->c2.z;
        t = 1.0F / njSqrt(bx * bx + by * by + bz * bz);
        bx *= t;
        by *= t;
        bz *= t;
        d = bx * ax + by * ay + bz * az;
        if (njAbs(d) > PARALLEL_COSINE) {
            NJS_POINT3 p, q;

            /* p and q are a's cap centers projected onto the line through b's
             * axis. the axes are near parallel, so a->c1's distance from p
             * stands for the distance between them. a projection lies between
             * b's cap centers where its distances to them sum to length_b,
             * within EPSILON */
            t = bx * (a->c1.x - b->c1.x) + by * (a->c1.y - b->c1.y) +
                bz * (a->c1.z - b->c1.z);
            p.x = bx * t + b->c1.x;
            p.y = by * t + b->c1.y;
            p.z = bz * t + b->c1.z;
            t = bx * (a->c2.x - b->c1.x) + by * (a->c2.y - b->c1.y) +
                bz * (a->c2.z - b->c1.z);
            q.x = bx * t + b->c1.x;
            q.y = by * t + b->c1.y;
            q.z = bz * t + b->c1.z;
            d = DIST2(a->c1, p);
            if (d < SQUARE(h1->r + h2->r)) {
                sum = DIST(b->c1, p) + DIST(b->c2, p);
                if (njAbs(length_b - sum) <= EPSILON) {
                    return 1;
                }
                sum = DIST(b->c1, q) + DIST(b->c2, q);
                if (njAbs(length_b - sum) <= EPSILON) {
                    return 1;
                }

                /* neither projection lies between b's cap centers. they then
                 * count as touching where a and b have cap centers closer than
                 * the radii's sum. reach_squared is that sum's square */
                reach_squared = SQUARE(h1->r + h2->r);
                d = DIST2(b->c1, a->c1);
                if (reach_squared > d) {
                    return 1;
                }
                d = DIST2(b->c1, a->c2);
                if (reach_squared > d) {
                    return 1;
                }
                d = DIST2(b->c2, a->c1);
                if (reach_squared > d) {
                    return 1;
                }
                d = DIST2(b->c2, a->c2);
                if (reach_squared > d) {
                    return 1;
                }
            }
        } else {
            NJS_LINE la, lb;
            NJS_POINT3 p, q, pa, pb;
            Float a1, a2, b1, b2;

            /* p and q are the nearest points of the lines through a's and
             * b's axes. pa is p where p lies between a's cap centers, and the
             * nearer cap center elsewhere. pb is q held to b's cap centers the
             * same way */
            la.px = a->c1.x;
            la.py = a->c1.y;
            la.pz = a->c1.z;
            la.vx = ax;
            la.vy = ay;
            la.vz = az;
            lb.px = b->c1.x;
            lb.py = b->c1.y;
            lb.pz = b->c1.z;
            lb.vx = bx;
            lb.vy = by;
            lb.vz = bz;
            njDistanceL2L(&la, &lb, &p, &q);
            a1 = DIST2(a->c1, p);
            a2 = DIST2(a->c2, p);
            b1 = DIST2(b->c1, q);
            b2 = DIST2(b->c2, q);
            a1 = njSqrt(a1);
            a2 = njSqrt(a2);
            b1 = njSqrt(b1);
            b2 = njSqrt(b2);
            if (a1 + a2 <= length_a) {
                COPY(pa, p);
            } else if (a2 > a1) {
                COPY(pa, a->c1);
            } else {
                COPY(pa, a->c2);
            }
            if (b1 + b2 <= length_b) {
                COPY(pb, q);
            } else if (b2 > b1) {
                COPY(pb, b->c1);
            } else {
                COPY(pb, b->c2);
            }
            d = DIST(pa, pb);
            if (a->r + b->r > d) {
                return 1;
            }
        }
    }
    return 0;
}
