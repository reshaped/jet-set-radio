#ifndef NJCNKFLAT_H
#define NJCNKFLAT_H

#include "ninja/njcnkbuf.h"

/* 1 / 3 rounded to five places, 1 part in 100,000 short of it */
#define THIRD 0.33333F

/* set normal to the unit face normal of triangle a, b, c, and center to its
 * centroid. a flat routine lights the whole triangle once, there. FLAT_LIGHT
 * and FLAT_SHADE light it into colors: the diffuse, then the offset color */
#define FLAT_FACE(a, b, c)                                                     \
    njGetPlaneNormal2(&(a)->p, &(b)->p, &(c)->p, &normal);                     \
    njUnitVector(&normal);                                                     \
    center.x = ((a)->p.x + (b)->p.x + (c)->p.x) * THIRD;                       \
    center.y = ((a)->p.y + (b)->p.y + (c)->p.y) * THIRD;                       \
    center.z = ((a)->p.z + (b)->p.z + (c)->p.z) * THIRD

#define FLAT_LIGHT(a, b, c, flip)                                              \
    FLAT_FACE(a, b, c);                                                        \
    njCalculateChunkLights(colors, &center, &normal, (flip))

/* the face normal's direction follows the order of a, b and c. that order
 * reverses on every other triangle of a strip. a double-sided routine reverses
 * a normal whose z is 0 or more, which points into the screen. a single-sided
 * routine draws front faces alone. it reverses the normal on the triangles
 * whose winding is negative */
#if defined(DOUBLE_SIDED) || defined(CNK_DB)
#define FLAT_SHADE(a, b, c)                                                    \
    FLAT_FACE(a, b, c);                                                        \
    if (normal.z < 0.0F) {                                                     \
        reverse = 0;                                                           \
    } else {                                                                   \
        reverse = 1;                                                           \
    }                                                                          \
    njCalculateChunkLights((NJS_ARGB *)colors, &center, &normal, reverse)
#else
#define FLAT_SHADE(a, b, c)                                                    \
    FLAT_FACE(a, b, c);                                                        \
    if (winding > 0.0F) {                                                      \
        njCalculateChunkLights((NJS_ARGB *)colors, &center, &normal, 0);       \
    } else {                                                                   \
        njCalculateChunkLights((NJS_ARGB *)colors, &center, &normal, 1);       \
    }
#endif

#endif
