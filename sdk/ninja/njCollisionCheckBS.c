#include <ninja.h>

void njGetSphereMinMax(NJS_SPHERE *sphere, NJS_POINT3 *min, NJS_POINT3 *max);

#define SQ(x) ((x) * (x))
#define DIST2(p, q) (SQ((p).x - (q).x) + SQ((p).y - (q).y) + SQ((p).z - (q).z))
#define EPSILON 0.025F
/* a box's faces, and each face's edges */
#define FACES 6
#define EDGES 4
#define MATCH(a, b)                                                            \
    (njAbs((a).x - (b).x) <= EPSILON && njAbs((a).y - (b).y) <= EPSILON &&     \
     njAbs((a).z - (b).z) <= EPSILON)

Int njCollisionCheckBS(NJS_BOX *box, NJS_SPHERE *sphere)
{
    NJS_POINT3 min1, max1, min2, max2;
    Int i, j;

    njGetBoxMinMax(box, &min1, &max1);
    njGetSphereMinMax(sphere, &min2, &max2);
    if (njCheckBBox(&min1, &max1, &min2, &max2)) {
        Int faces[FACES][4] = {{0, 1, 2, 3}, {4, 7, 6, 5}, {0, 3, 7, 4},
                               {2, 1, 5, 6}, {0, 4, 5, 1}, {3, 2, 6, 7}};
        NJS_VECTOR normals[FACES];
        /* neighbors[i][j] is the face across face i's edge from its corner j
         * to corner j + 1 */
        Int neighbors[FACES][EDGES] = {{4, 3, 5, 2}, {2, 5, 3, 4},
                                       {0, 5, 1, 4}, {0, 4, 1, 5},
                                       {2, 1, 3, 0}, {0, 3, 1, 2}};
        NJS_VECTOR v;
        NJS_POINT3 p;
        Float t, d, distance, side, len2;
        Int inside = 1;
        Int intersects;

#define VERTEX(k) box->v[faces[i][k]]
#define DELTA(k, coord) (VERTEX(k).coord - VERTEX(0).coord)
#define CROSS(u, w) (-(DELTA(1, u) * DELTA(2, w) - DELTA(1, w) * DELTA(2, u)))
#define NORMAL normals[i]
        /* normals[i] is face i's outward unit normal, from its first three
         * corners */
        for (i = 0; i < FACES; i++) {
            NORMAL.x = CROSS(y, z);
            NORMAL.y = CROSS(z, x);
            NORMAL.z = CROSS(x, y);
            t = 1.0F / njSqrt(NORMAL.x * NORMAL.x + NORMAL.y * NORMAL.y +
                              NORMAL.z * NORMAL.z);
            NORMAL.x *= t;
            NORMAL.y *= t;
            NORMAL.z *= t;
        }
        for (i = 0; i < FACES; i++) {
            intersects = 1;
            /* p is the sphere's center projected onto face i's plane.
             * distance is how far the center lies from the plane */
            d = -NORMAL.x * VERTEX(0).x - NORMAL.y * VERTEX(0).y -
                NORMAL.z * VERTEX(0).z;
            side = NORMAL.x * sphere->c.x + NORMAL.y * sphere->c.y +
                   NORMAL.z * sphere->c.z + d;
            len2 =
                NORMAL.x * NORMAL.x + NORMAL.y * NORMAL.y + NORMAL.z * NORMAL.z;
            t = -side / len2;
            p.x = NORMAL.x * t + sphere->c.x;
            p.y = NORMAL.y * t + sphere->c.y;
            p.z = NORMAL.z * t + sphere->c.z;
            distance = njSqrt(DIST2(p, sphere->c));
            /* q is p projected onto the line through face i's edge from corner
             * a to corner b. dir is the unit vector from p to q. it matches
             * the normal of neighbors[i][a] where p is inward of the edge. the
             * sphere then need only reach the plane. elsewhere the circle the
             * plane cuts from the sphere has to reach q */
            for (j = 0; j < EDGES; j++) {
                Int edge[5] = {0, 1, 2, 3, 0};
                NJS_POINT3 q;
                NJS_VECTOR dir;
                Int a = edge[j], b = edge[j + 1];
#define START VERTEX(a)
#define END VERTEX(b)
                dir.x = START.x - END.x;
                dir.y = START.y - END.y;
                dir.z = START.z - END.z;
                t = (dir.x * (p.x - START.x) + dir.y * (p.y - START.y) +
                     dir.z * (p.z - START.z)) /
                    (dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
                q.x = dir.x * t + START.x;
                q.y = dir.y * t + START.y;
                q.z = dir.z * t + START.z;
                dir.x = q.x - p.x;
                dir.y = q.y - p.y;
                dir.z = q.z - p.z;
                t = 1.0F /
                    njSqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
                dir.x *= t;
                dir.y *= t;
                dir.z *= t;
                if (MATCH(normals[neighbors[i][a]], dir) &&
                    distance <= sphere->r) {
                    intersects &= 1;
                } else if (distance <= sphere->r) {
                    Float r2 = SQ(sphere->r) - SQ(distance);
                    Float d2 = DIST2(p, q);
                    if (d2 <= r2) {
                        intersects &= 1;
                    } else {
                        intersects = 0;
                    }
                } else {
                    intersects = 0;
                }
            }
            if (intersects) {
                return 1;
            }
            /* a sphere within the box touches no face, so the center is
             * tested too. inside stays set while v, from the center toward p,
             * matches each face's outward normal */
            v.x = p.x - sphere->c.x;
            v.y = p.y - sphere->c.y;
            v.z = p.z - sphere->c.z;
            t = 1.0F / njSqrt(v.x * v.x + v.y * v.y + v.z * v.z);
            v.x *= t;
            v.y *= t;
            v.z *= t;
            if (MATCH(NORMAL, v)) {
                inside &= 1;
            } else {
                inside = 0;
            }
        }
        if (inside) {
            return 1;
        }
    }
    return 0;
}
