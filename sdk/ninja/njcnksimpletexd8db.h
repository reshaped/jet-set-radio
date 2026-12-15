#ifndef NJCNKSIMPLETEXD8DB_H
#define NJCNKSIMPLETEXD8DB_H

#include <kamui.h>
#include <machine.h>
#include <sg_xpt.h>
#include "ninja/njcnksimplebuf.h"

Uint32 *njCnkSimpleTextureD8DbNearClip(NJS_CNK_SIMPLE_BUF *a,
                                       NJS_CNK_SIMPLE_BUF *b,
                                       NJS_CNK_SIMPLE_BUF *c, Uint32 *sq,
                                       Float u0, Float v0, Float u1, Float v1,
                                       Float u2, Float v2);

Uint32 *njCnkSimpleTextureD8EnvDbNearClip(NJS_CNK_SIMPLE_BUF *a,
                                          NJS_CNK_SIMPLE_BUF *b,
                                          NJS_CNK_SIMPLE_BUF *c, Uint32 *sq);

/* the D8 textured strips' vertex steps. a D8 vertex's inten and spec hold its
 * packed ARGB colors. Float variables carry them with no arithmetic, which
 * leaves their bits as they are. D8_LOAD_POSITION reads vertex's screen
 * position, 1 / z and diffuse color, and leaves pos at spec. D8_WRITE_VERTEX
 * sends one vertex through the store queue at sq with cmd. D8_EMIT sends vertex
 * with texU and texV. D8_EMIT_ENV sends it with u and v made from its nx and
 * ny. both count it in emitted */
#define D8_LOAD_POSITION(vertex)                                               \
    {                                                                          \
        pos = &(vertex)->x;                                                    \
        x = *pos++;                                                            \
        y = *pos++;                                                            \
        ooz = *pos++;                                                          \
        diffuse = *pos++;                                                      \
    }

#define D8_WRITE_VERTEX(cmd, texU, texV)                                       \
    {                                                                          \
        sq += 8;                                                               \
        *(Float *)--sq = specular;                                             \
        *(Float *)--sq = diffuse;                                              \
        *(Float *)--sq = (texV);                                               \
        *(Float *)--sq = (texU);                                               \
        *(Float *)--sq = ooz;                                                  \
        *(Float *)--sq = y;                                                    \
        *(Float *)--sq = x;                                                    \
        *--sq = (cmd);                                                         \
        prefetch(sq);                                                          \
        sq += 8;                                                               \
    }

#define D8_EMIT(vertex, cmd, texU, texV)                                       \
    {                                                                          \
        D8_LOAD_POSITION(vertex);                                              \
        specular = *pos;                                                       \
        D8_WRITE_VERTEX(cmd, texU, texV);                                      \
        emitted++;                                                             \
    }

#define D8_EMIT_ENV(vertex, cmd)                                               \
    {                                                                          \
        D8_LOAD_POSITION(vertex);                                              \
        specular = *pos++;                                                     \
        u = *pos++ * 0.5F + offset_u;                                          \
        v = *pos * 0.5F + offset_v;                                            \
        D8_WRITE_VERTEX(cmd, u, v);                                            \
        emitted++;                                                             \
    }

#endif
