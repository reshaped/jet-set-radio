#ifndef NJCNKTEX_H
#define NJCNKTEX_H

#include <kamui.h>
#include <machine.h>
#include <sg_xpt.h>

#include "ninja/njcnkbuf.h"

/* an environment-mapped strip skips each index's UV pair. MAP_UV makes the
 * vertex's u and v from its normal instead. they take v.x and v.y from -1 to 1
 * onto the texture's 0 to 1. otherwise READ_UV reads the pair, times scale */
#ifdef CNK_ENV
#define READ_UV(u, v) p += 2
#define DECLARE_UV register Float tu, tv;
#define MAP_UV(vertex)                                                         \
    tu = (vertex)->v.x * 0.5F + 0.5F;                                          \
    tv = (vertex)->v.y * 0.5F + 0.5F
#define VERTEX_U(u) tu
#define VERTEX_V(v) tv
#else
#define READ_UV(u, v)                                                          \
    (u) = *p++ * scale;                                                        \
    (v) = *p++ * scale
#define DECLARE_UV
#define MAP_UV(vertex)
#define VERTEX_U(u) (u)
#define VERTEX_V(v) (v)
#endif

/* in a VN strip a normal follows each UV pair, as three Sint16s in units of
 * NORMAL_SCALE. READ_NORMAL transforms it by the current matrix into vertex's
 * v */
#ifdef CNK_VN
#define READ_NORMAL(vertex)                                                    \
    {                                                                          \
        strip_normal.x = *p++ * NORMAL_SCALE;                                  \
        strip_normal.y = *p++ * NORMAL_SCALE;                                  \
        strip_normal.z = *p++ * NORMAL_SCALE;                                  \
        njCalcVector(NULL, &strip_normal, &(vertex)->v);                       \
    }
#else
#define READ_NORMAL(vertex)
#endif

/* a flat-shaded routine sends each vertex in diffuse and specular, the colors
 * of the last face it lit. without CNK_FLAT or CNK_LIT, SHADE_VERTEX sends a
 * vertex in its own two colors where its vtype is set. any other goes out in
 * diffuse and specular */
#ifdef CNK_FLAT
#define DECLARE_COLORS
#define SHADE_VERTEX(index, vertex)
#define VERTEX_BASE diffuse
#define VERTEX_OFFSET specular
#else
#define DECLARE_COLORS register Uint32 base, offset;
#define VERTEX_BASE base
#define VERTEX_OFFSET offset
#ifndef CNK_LIT
#define SHADE_VERTEX(index, vertex)                                            \
    {                                                                          \
        if ((vertex)->vtype) {                                                 \
            base = (vertex)->col.argb[0];                                      \
            offset = (vertex)->col.argb[1];                                    \
        } else {                                                               \
            base = diffuse;                                                    \
            offset = specular;                                                 \
        }                                                                      \
    }
#endif
#endif

/* PREFETCH_NORMAL prefetches a vertex's second cache line, which holds v and
 * its colors. a D8 routine skips the prefetch, as its strip holds the colors.
 * a lit D8 strip still reads v there */
#ifdef CNK_D8
#define PREFETCH_NORMAL(pos)
#else
#define PREFETCH_NORMAL(pos) prefetch((pos) + 8)
#endif

/* WRITE_VERTEX sends vertex through the store queue at sq with cmd and its UV
 * pair. pos starts at the vertex's first word, clip, to prefetch the line after
 * it. it then steps to sx. EMIT_VERTEX also counts the vertex in emitted */
#define WRITE_VERTEX(index, vertex, u, v, cmd)                                 \
    {                                                                          \
        register Float *pos;                                                   \
        register Float x, y, z;                                                \
        DECLARE_COLORS                                                         \
        DECLARE_UV                                                             \
                                                                               \
        pos = (Float *)(vertex);                                               \
        PREFETCH_NORMAL(pos);                                                  \
        pos++;                                                                 \
        x = *pos++;                                                            \
        y = *pos++;                                                            \
        z = *pos;                                                              \
        SHADE_VERTEX(index, vertex);                                           \
        MAP_UV(vertex);                                                        \
        sq += 8;                                                               \
        *--sq = VERTEX_OFFSET;                                                 \
        *--sq = VERTEX_BASE;                                                   \
        *(Float *)--sq = VERTEX_V(v);                                          \
        *(Float *)--sq = VERTEX_U(u);                                          \
        *(Float *)--sq = z;                                                    \
        *(Float *)--sq = y;                                                    \
        *(Float *)--sq = x;                                                    \
        *--sq = (cmd);                                                         \
        prefetch(sq);                                                          \
        sq += 8;                                                               \
    }

#define EMIT_VERTEX(index, vertex, u, v, cmd)                                  \
    {                                                                          \
        WRITE_VERTEX(index, vertex, u, v, cmd);                                \
        emitted++;                                                             \
    }

#endif
