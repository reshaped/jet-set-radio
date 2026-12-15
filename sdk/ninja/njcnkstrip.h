#ifndef NJCNKSTRIP_H
#define NJCNKSTRIP_H

#include "ninja/njcnkbuf.h"

/* READ_VERTEX points vertex at the vertex of the strip's next index. in a VN
 * strip a normal follows each index, as three Sint16s in units of NORMAL_SCALE.
 * READ_VERTEX transforms it by the current matrix into the vertex's v */
#ifdef VERTEX_NORMALS
#define READ_VERTEX(vertex)                                                    \
    (vertex) = &vertices[*strip++];                                            \
    vertex_normal.x = *strip++ * NORMAL_SCALE;                                 \
    vertex_normal.y = *strip++ * NORMAL_SCALE;                                 \
    vertex_normal.z = *strip++ * NORMAL_SCALE;                                 \
    njCalcVector(NULL, &vertex_normal, &(vertex)->v)
#else
#define READ_VERTEX(vertex) (vertex) = &vertices[*strip++]
#endif

#endif
