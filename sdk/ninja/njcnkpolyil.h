/* the unlit strip routines, njCnkPolygonIL and its kin. a vertex with colors of
 * its own, of any vtype but VTYPE_NO_COLOR, goes out in them. any other goes
 * out in the material's diffuse, and with ENVIRONMENT its specular as the
 * offset color */
#include <kamui.h>
#include <machine.h>
#include <sg_xpt.h>

#include "ninja/njcnkstrip.h"

/* both PREFETCH_ATTRIBUTES prefetch the vertex's second cache line, from vtype
 * on, which STORE_COLOR reads */
#ifdef ENVIRONMENT
#define PREFETCH_ATTRIBUTES(vertex) prefetch(pos + 8)
#define STORE_COLOR(vertex)                                                    \
    if ((vertex)->vtype) {                                                     \
        color = (vertex)->col.argb[0];                                         \
        offset = (vertex)->col.argb[1];                                        \
    } else {                                                                   \
        color = diffuse;                                                       \
        offset = specular;                                                     \
    }                                                                          \
    u = (vertex)->v.x * 0.5F + 0.5F;                                           \
    v = (vertex)->v.y * 0.5F + 0.5F;                                           \
    sq += 8;                                                                   \
    *--sq = offset;                                                            \
    *--sq = color;                                                             \
    *(Float *)--sq = v;                                                        \
    *(Float *)--sq = u
#else
#define PREFETCH_ATTRIBUTES(vertex) prefetch(&(vertex)->vtype)
#define STORE_COLOR(vertex)                                                    \
    if ((vertex)->vtype) {                                                     \
        color = (vertex)->col.argb[0];                                         \
    } else {                                                                   \
        color = diffuse;                                                       \
    }                                                                          \
    sq += 7;                                                                   \
    *--sq = color;                                                             \
    sq -= 2
#endif

/* send vertex through the store queue at sq with command, and move sq past it.
 * words 0 to 3 take command and the vertex's sx, sy and ooz. STORE_COLOR fills
 * word 6, or with ENVIRONMENT words 4 to 7. prefetch(sq) writes the queue's 8
 * words out */
#define EMIT(vertex, command)                                                  \
    {                                                                          \
        register Float *pos;                                                   \
        register Float x, y, z;                                                \
        register Uint32 color, offset;                                         \
        register Float u, v;                                                   \
        pos = (Float *)(vertex);                                               \
        PREFETCH_ATTRIBUTES(vertex);                                           \
        pos++;                                                                 \
        x = *pos++;                                                            \
        y = *pos++;                                                            \
        z = *pos;                                                              \
        STORE_COLOR(vertex);                                                   \
        *(Float *)--sq = z;                                                    \
        *(Float *)--sq = y;                                                    \
        *(Float *)--sq = x;                                                    \
        *--sq = (command);                                                     \
        prefetch(sq);                                                          \
        sq += 8;                                                               \
    }

#if defined(NEAR_CLIP) && defined(DOUBLE_SIDED)
Uint32 *NEAR_CLIP(NJS_CNK_VERTEX_BUF *a, NJS_CNK_VERTEX_BUF *b,
                  NJS_CNK_VERTEX_BUF *c, Uint32 *sq);
#elif defined(NEAR_CLIP)
Uint32 *NEAR_CLIP(NJS_CNK_VERTEX_BUF *a, NJS_CNK_VERTEX_BUF *b,
                  NJS_CNK_VERTEX_BUF *c, Uint32 *sq, Float winding);
#endif

Uint32 *POLYGON_NAME(Sint16 *strip, NJS_CNK_VERTEX_BUF *vertices, Uint32 strips,
                     Uint32 *sq)
{
    /* nothing reads or writes diffuse_color or specular_color */
    NJS_ARGB diffuse_color, specular_color;
#ifdef VERTEX_NORMALS
    NJS_VECTOR vertex_normal;
#endif
    register NJS_CNK_VERTEX_BUF *a, *b, *c;
    register Uint32 diffuse;
#ifdef ENVIRONMENT
    register Uint32 specular;
#endif
    register Int n;
    register Uint32 user;
#ifndef DOUBLE_SIDED
    register Float winding, side;
#endif
    register Int emitted, drawn, tested;
#ifdef NEAR_CLIP
    register Int clip;
#endif

    diffuse = njRgbPack(&_nj_light_material_.diffuse);
#ifdef ENVIRONMENT
    specular = njRgbPack(&_nj_light_material_.specular);
#endif
    prefetch(strip + 3);
    user = (strips >> 14) & 3;
    strips &= 0x3fff;
    tested = drawn = 0;
    do {
        n = *strip++;
        READ_VERTEX(a);
        prefetch(a);
#ifndef DOUBLE_SIDED
        winding = 1.0F;
#endif
        if (n < 0) {
            n = -n;
#ifndef DOUBLE_SIDED
            winding = -1.0F;
#endif
        }
        tested += n;
        n -= 2;
        emitted = 0;
        READ_VERTEX(b);
        prefetch(b);
        do {
            READ_VERTEX(c);
            prefetch(c);
#ifdef NEAR_CLIP
            /* a triangle with any clip set ends the strip being sent. NEAR_CLIP
             * takes it unless all three vertices have clip set */
            clip = 0;
            if (a->clip || b->clip || c->clip) {
                clip = 1;
#ifndef DOUBLE_SIDED
                side = 1.0F;
#endif
            }
#endif
#ifndef DOUBLE_SIDED
#ifdef NEAR_CLIP
            else
#endif
            {
                side = ((b->sx - a->sx) * (c->sy - b->sy) -
                        (b->sy - a->sy) * (c->sx - b->sx)) *
                       winding;
            }
            if (side < 0.0F)
#elif defined(NEAR_CLIP)
            if (!clip)
#endif
            {
                if (!emitted) {
                    EMIT(a, KM_VERTEXPARAM_NORMAL);
                    emitted++;
                }
                EMIT(b, KM_VERTEXPARAM_NORMAL);
                emitted++;
            }
#if !defined(DOUBLE_SIDED) || defined(NEAR_CLIP)
            else if (emitted) {
                EMIT(b, KM_VERTEXPARAM_ENDOFSTRIP);
#ifdef ENVIRONMENT
                drawn += emitted + 1;
#else
                emitted++;
                drawn += emitted;
#endif
                emitted = 0;
            }
#endif
#ifdef NEAR_CLIP
            if (clip && !(a->clip & b->clip & c->clip)) {
#ifdef DOUBLE_SIDED
                sq = NEAR_CLIP(a, b, c, sq);
#else
                sq = NEAR_CLIP(a, b, c, sq, winding);
#endif
            }
#endif
            strip += user;
            prefetch(strip + 3);
#ifndef DOUBLE_SIDED
            winding = -winding;
#endif
            a = b;
            b = c;
        } while (--n);
        if (emitted) {
            EMIT(c, KM_VERTEXPARAM_ENDOFSTRIP);
            drawn += emitted + 1;
        }
    } while (--strips);
    _nj_draw_polygon_ += drawn;
    _nj_calc_polygon_ += tested;
    return sq;
}
