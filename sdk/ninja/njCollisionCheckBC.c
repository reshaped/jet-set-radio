#include <ninja.h>

#define SQR(x) ((x) * (x))
#define DISTANCE(a, b)                                                         \
    njSqrt(SQR((a).x - (b).x) + SQR((a).y - (b).y) + SQR((a).z - (b).z))
#define DOT(a, b) ((a).x * (b).x + (a).y * (b).y + (a).z * (b).z)
#define SUB(dst, a, b)                                                         \
    (dst).x = (a).x - (b).x;                                                   \
    (dst).y = (a).y - (b).y;                                                   \
    (dst).z = (a).z - (b).z
#define NORMALIZE(v, scale)                                                    \
    (scale) = 1.0F / njSqrt(DOT(v, v));                                        \
    (v).x *= (scale);                                                          \
    (v).y *= (scale);                                                          \
    (v).z *= (scale)
#define POINT(dst, v, t, p)                                                    \
    (dst).x = (v).x * (t) + (p).x;                                             \
    (dst).y = (v).y * (t) + (p).y;                                             \
    (dst).z = (v).z * (t) + (p).z
#define EPSILON 0.025F
/* a box's faces, and each face's edges */
#define FACES 6
#define EDGES 4
#define VERTEX(j) box->v[faces[i][j]]
#define ACROSS(j) normals[neighbors[i][j]]
#define PLANE(n, p) (-(n).x * (p).x - (n).y * (p).y - (n).z * (p).z)
#define MATCH(a, b)                                                            \
    (njAbs((a).x - (b).x) <= EPSILON && njAbs((a).y - (b).y) <= EPSILON &&     \
     njAbs((a).z - (b).z) <= EPSILON)
#define DELTA(k, coord) (VERTEX(k).coord - VERTEX(0).coord)
#define CROSS(u, w) (-(DELTA(1, u) * DELTA(2, w) - DELTA(1, w) * DELTA(2, u)))

Int njCollisionCheckBC(NJS_BOX *box, NJS_CAPSULE *capsule)
{
    NJS_POINT3 min1, max1, min2, max2;

    njGetBoxMinMax(box, &min1, &max1);
    njGetCapsuleMinMax(capsule, &min2, &max2);
    if (njCheckBBox(&min1, &max1, &min2, &max2)) {
        Int faces[FACES][4] = {{0, 1, 2, 3}, {4, 7, 6, 5}, {0, 3, 7, 4},
                               {2, 1, 5, 6}, {0, 4, 5, 1}, {3, 2, 6, 7}};
        NJS_VECTOR normals[FACES];
        /* neighbors[i][j] is the face across face i's edge from its corner j
         * to corner j + 1 */
        Int neighbors[FACES][EDGES] = {{4, 3, 5, 2}, {2, 5, 3, 4},
                                       {0, 5, 1, 4}, {0, 4, 1, 5},
                                       {2, 1, 3, 0}, {0, 3, 1, 2}};
        NJS_VECTOR axis;
        Float t, d, axis_length, a, b, side, slope, k, t2, slope2;
        Int i, j;
        Int inside1 = 1, inside2 = 1;
        Int touch1 = 0, touch2 = 0;
        Int count1 = 0, count2 = 0;
        Float sum1 = 0, sum2 = 0;

        axis_length = njDistanceP2P(&capsule->c1, &capsule->c2);
        SUB(axis, capsule->c2, capsule->c1);
        NORMALIZE(axis, t);

        /* normals[i] is face i's outward unit normal, from its first three
         * corners */
        for (i = 0; i < FACES; i++) {
            normals[i].x = CROSS(y, z);
            normals[i].y = CROSS(z, x);
            normals[i].z = CROSS(x, y);
            NORMALIZE(normals[i], t);
        }

        for (i = 0; i < FACES; i++) {
            Int inside = 1;
            Int edge = 0, corner = 0, count = 0;

            k = DOT(axis, normals[i]);
            if (njAbs(k) > EPSILON) {
                NJS_POINT3 p, q;
                NJS_VECTOR v, w;

                /* p is where the line through the capsule's axis crosses face
                 * i's plane. a and b are p's distances from c1 and c2 */
                d = PLANE(normals[i], VERTEX(0));
                side = DOT(normals[i], capsule->c1) + d;
                slope = DOT(normals[i], axis);
                t = -side / slope;
                POINT(p, axis, t, capsule->c1);
                a = DISTANCE(p, capsule->c1);
                b = DISTANCE(p, capsule->c2);

                /* q is p projected onto the line through face i's edge from
                 * corner m to corner n. v is the unit vector from p to q.
                 * ACROSS(m) is the normal of the face across that edge. v
                 * matches it, each component within EPSILON, where p is inward
                 * of the edge */
                for (j = 0; j < EDGES; j++) {
                    Int indices[5] = {0, 1, 2, 3, 0};
                    Int m = indices[j], n = indices[j + 1];
                    Float x, y, z, diff;

                    SUB(w, VERTEX(m), VERTEX(n));
                    t = (w.x * (p.x - VERTEX(m).x) + w.y * (p.y - VERTEX(m).y) +
                         w.z * (p.z - VERTEX(m).z)) /
                        DOT(w, w);
                    POINT(q, w, t, VERTEX(m));
                    SUB(v, q, p);
                    NORMALIZE(v, t);
                    x = njAbs(ACROSS(m).x - v.x);
                    y = njAbs(ACROSS(m).y - v.y);
                    z = njAbs(ACROSS(m).z - v.z);
                    diff = njAbs(a - axis_length + b);
                    if (x <= EPSILON && y <= EPSILON && z <= EPSILON &&
                        (a <= capsule->r || b <= capsule->r ||
                         diff <= EPSILON)) {
                        inside &= 1;
                        count++;
                    } else {
                        Float d1, d2, length, shortest, radius, dist;

                        inside = 0;
                        d1 = DISTANCE(VERTEX(m), q);
                        d2 = DISTANCE(VERTEX(n), q);
                        length = DISTANCE(VERTEX(m), VERTEX(n));
                        shortest = a < b ? a : b;
                        radius = njSqrt(SQR(capsule->r) - SQR(shortest));
                        if (length + EPSILON >= d1 + d2 - EPSILON) {
                            dist = DISTANCE(p, q);
                            if (radius > dist) {
                                edge++;
                            }
                        } else {
                            d1 = DISTANCE(VERTEX(m), p);
                            d2 = DISTANCE(VERTEX(n), p);
                            if (radius >= d1 || radius >= d2) {
                                corner++;
                            }
                        }
                    }
                }
                if (inside || edge + count == EDGES ||
                    corner + count == EDGES) {
                    return 1;
                }
            }
            {
                NJS_POINT3 p, q;
                NJS_VECTOR v, w;

                /* @bug t2 reuses side, c1's distance from the plane. q is then
                 * not c2's projection onto the plane, and the c2 tests repeat
                 * c1's */
                d = PLANE(normals[i], VERTEX(0));
                side = DOT(normals[i], capsule->c1) + d;
                slope = DOT(normals[i], normals[i]);
                t = -side / slope;
                slope2 = DOT(normals[i], normals[i]);
                t2 = -side / slope2;
                POINT(p, normals[i], t, capsule->c1);
                POINT(q, normals[i], t2, capsule->c2);
                SUB(v, p, capsule->c1);
                NORMALIZE(v, t);
                SUB(w, q, capsule->c2);
                NORMALIZE(w, t);
                if (MATCH(normals[i], v)) {
                    inside1 &= 1;
                    count1++;
                } else {
                    inside1 = 0;
                    d = DISTANCE(capsule->c1, p);
                    if (d <= capsule->r) {
                        touch1++;
                    }
                    sum1 += d;
                }
                if (MATCH(normals[i], w)) {
                    inside2 &= 1;
                    count2++;
                } else {
                    inside2 = 0;
                    d = DISTANCE(capsule->c2, q);
                    if (d <= capsule->r) {
                        touch2++;
                    }
                    sum2 += d;
                }
            }
        }
        if (inside1 || inside2 || touch1 + count1 == FACES ||
            touch2 + count2 == FACES) {
            if (touch1 == 2 && SQR(sum1) < SQR(capsule->r) * 2.0F) {
                return 1;
            } else if (touch2 == 2 && SQR(sum2) < SQR(capsule->r) * 2.0F) {
                return 1;
            } else if (touch1 < 2 || touch2 < 2) {
                return 1;
            }
        }
    }
    return 0;
}
