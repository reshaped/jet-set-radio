#ifndef NJCNKSIMPLED8_H
#define NJCNKSIMPLED8_H

#include <kamui.h>
#include <machine.h>
#include "ninja/njcnksimplebuf.h"
#include <sg_xpt.h>

Uint32 *njCnkSimplePolygonD8NearClip(NJS_CNK_SIMPLE_BUF *a,
                                     NJS_CNK_SIMPLE_BUF *b,
                                     NJS_CNK_SIMPLE_BUF *c, Uint32 *sq,
                                     Float winding);
Uint32 *njCnkSimplePolygonD8DbNearClip(NJS_CNK_SIMPLE_BUF *a,
                                       NJS_CNK_SIMPLE_BUF *b,
                                       NJS_CNK_SIMPLE_BUF *c, Uint32 *sq);
Uint32 *njCnkSimpleTextureD8EnvNearClip(NJS_CNK_SIMPLE_BUF *a,
                                        NJS_CNK_SIMPLE_BUF *b,
                                        NJS_CNK_SIMPLE_BUF *c, Uint32 *sq,
                                        Float winding);
Uint32 *njCnkSimpleTextureD8EnvDbNearClip(NJS_CNK_SIMPLE_BUF *a,
                                          NJS_CNK_SIMPLE_BUF *b,
                                          NJS_CNK_SIMPLE_BUF *c, Uint32 *sq);

/* LOAD_COMPONENTS reads the vertex at pos from x on. x, y and ooz take its
 * screen position and 1 / z, and color takes its color word. with ENVIRONMENT
 * it also reads spec, and makes u and v from nx and ny. STORE_VERTEX sends what
 * it read through the store queue at sq with command, and moves sq past it */
#ifdef ENVIRONMENT
#define LOAD_COMPONENTS()                                                      \
    x = *pos++;                                                                \
    y = *pos++;                                                                \
    ooz = *pos++;                                                              \
    color = *pos++;                                                            \
    spec = *pos++;                                                             \
    u = *pos++ * 0.5F + us;                                                    \
    v = *pos * 0.5F + vs;

#define STORE_VERTEX(command)                                                  \
    sq += 8;                                                                   \
    *(Float *)--sq = spec;                                                     \
    *(Float *)--sq = color;                                                    \
    *(Float *)--sq = v;                                                        \
    *(Float *)--sq = u;                                                        \
    *(Float *)--sq = ooz;                                                      \
    *(Float *)--sq = y;                                                        \
    *(Float *)--sq = x;                                                        \
    *--sq = (command);                                                         \
    prefetch(sq);                                                              \
    sq += 8;
#else
#define LOAD_COMPONENTS()                                                      \
    x = *pos++;                                                                \
    y = *pos++;                                                                \
    ooz = *pos++;                                                              \
    color = *pos;

/* an untextured vertex doesn't use its UVs or offset color. so words 4, 5 and 7
 * are left as they are */
#define STORE_VERTEX(command)                                                  \
    sq += 7;                                                                   \
    *(Float *)--sq = color;                                                    \
    sq -= 2;                                                                   \
    *(Float *)--sq = ooz;                                                      \
    *(Float *)--sq = y;                                                        \
    *(Float *)--sq = x;                                                        \
    *--sq = (command);                                                         \
    prefetch(sq);                                                              \
    sq += 8;
#endif

#define EMIT(vertex, command)                                                  \
    pos = &(vertex)->x;                                                        \
    LOAD_COMPONENTS()                                                          \
    STORE_VERTEX(command)                                                      \
    emitted++;

#endif
