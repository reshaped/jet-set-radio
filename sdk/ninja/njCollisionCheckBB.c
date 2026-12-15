#include <ninja.h>

typedef struct {
    NJS_POINT3 v[4];
} NJS_RECT;

Int njCheckOverlappedRect(NJS_RECT *a, NJS_RECT *b);
Int njCheckInsideRect(NJS_RECT *a, NJS_RECT *b);

/* njCheckInsideRect's result with a bit set for each of its three
 * projections, onto xy, xz and yz */
#define INSIDE_EVERY_PROJECTION 7

#define CORNER(face, box, index, i)                                            \
    face.v[i].x = box->v[index[i]].x;                                          \
    face.v[i].y = box->v[index[i]].y;                                          \
    face.v[i].z = box->v[index[i]].z

Int njCollisionCheckBB(NJS_BOX *h1, NJS_BOX *h2)
{
    NJS_POINT3 min1, max1, min2, max2;
    Int inside = 0;

    njGetBoxMinMax(h1, &min1, &max1);
    njGetBoxMinMax(h2, &min2, &max2);
    if (njCheckBBox(&min1, &max1, &min2, &max2)) {
        Int faces[6][4] = {{0, 1, 2, 3}, {4, 5, 6, 7}, {0, 3, 7, 4},
                           {2, 1, 5, 6}, {0, 4, 5, 1}, {3, 2, 6, 7}};
        NJS_RECT a, b;
        Int i, j;

        for (i = 0; i < 6; i++) {
            CORNER(a, h1, faces[i], 0);
            CORNER(a, h1, faces[i], 1);
            CORNER(a, h1, faces[i], 2);
            CORNER(a, h1, faces[i], 3);
            for (j = 0; j < 6; j++) {
                CORNER(b, h2, faces[j], 0);
                CORNER(b, h2, faces[j], 1);
                CORNER(b, h2, faces[j], 2);
                CORNER(b, h2, faces[j], 3);
                if (njCheckOverlappedRect(&a, &b)) {
                    return 1;
                }
                /* inside gathers the projections in which one face of a pair
                 * holds a corner of the other. a box within the other may
                 * show the three on different pairs */
                inside |= njCheckInsideRect(&a, &b);
                if (inside == INSIDE_EVERY_PROJECTION) {
                    return 1;
                }
            }
        }
    }
    return 0;
}
