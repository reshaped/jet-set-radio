#include <kamui.h>
#include <machine.h>
#include <sg_xpt.h>

#include "ninja/njcnkflat.h"
#include "ninja/njcnkstrip.h"

/* a flat triangle takes its color from its last vertex. so the loop shades a
 * triangle after it sends b. the color goes out with c, as the next triangle's
 * b or as the strip's last vertex. with ENVIRONMENT, each vertex still takes
 * its own u and v from its normal */
#ifdef ENVIRONMENT
#define LOAD_UV(vertex)                                                        \
    u = (vertex)->v.x * 0.5F + 0.5F;                                           \
    v = (vertex)->v.y * 0.5F + 0.5F
#define STORE_COLOR()                                                          \
    sq += 8;                                                                   \
    *--sq = specular;                                                          \
    *--sq = diffuse;                                                           \
    *(Float *)--sq = v;                                                        \
    *(Float *)--sq = u
#else
#define LOAD_UV(vertex)
#define STORE_COLOR()                                                          \
    sq += 7;                                                                   \
    *--sq = diffuse;                                                           \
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
        register Float u, v;                                                   \
        pos = (Float *)(vertex);                                               \
        prefetch(pos + 8);                                                     \
        pos++;                                                                 \
        x = *pos++;                                                            \
        y = *pos++;                                                            \
        z = *pos;                                                              \
        LOAD_UV(vertex);                                                       \
        STORE_COLOR();                                                         \
        *(Float *)--sq = z;                                                    \
        *(Float *)--sq = y;                                                    \
        *(Float *)--sq = x;                                                    \
        *--sq = (command);                                                     \
        prefetch(sq);                                                          \
        sq += 8;                                                               \
    }

#ifdef NEAR_CLIP
Uint32 *NEAR_CLIP(NJS_CNK_VERTEX_BUF *a, NJS_CNK_VERTEX_BUF *b,
                  NJS_CNK_VERTEX_BUF *c, Uint32 *sq, Float winding);
#endif

/* send the strips as a Strip routine does, and shade each triangle flat */
Uint32 *POLYGON_NAME(Sint16 *strip, NJS_CNK_VERTEX_BUF *vertices, Uint32 strips,
                     Uint32 *sq)
{
    NJS_ARGB colors[2];
    NJS_POINT3 center;
    NJS_VECTOR normal;
#ifdef VERTEX_NORMALS
    NJS_VECTOR vertex_normal;
#endif
    register NJS_CNK_VERTEX_BUF *a, *b, *c;
    /* a strip's first two vertices complete no triangle, so no triangle takes
     * their color. they go out with whatever diffuse holds, which the original
     * leaves unset */
    register Uint32 diffuse;
#ifdef ENVIRONMENT
    register Uint32 specular;
#endif
    register Int n;
    register Uint32 user;
    register Float winding, side;
    register Int emitted, drawn, tested;
#ifdef DOUBLE_SIDED
    register Int reverse;
#endif
#ifdef NEAR_CLIP
    register Int clip;
#endif

#ifdef NONMATCHING
    diffuse = 0;
#ifdef ENVIRONMENT
    specular = 0;
#endif
#endif
    prefetch(strip + 3);
    user = (strips >> 14) & 3;
    strips &= 0x3fff;
    drawn = 0;
    tested = 0;
    do {
        n = *strip++;
        READ_VERTEX(a);
        prefetch(a);
        winding = 1.0F;
        if (n < 0) {
            n = -n;
            winding = -1.0F;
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
            /* a triangle with any clip set ends the run. NEAR_CLIP takes it
             * unless all three vertices have clip set */
            clip = 0;
            if (a->clip || b->clip || c->clip) {
                clip = 1;
#ifndef DOUBLE_SIDED
                side = 1.0F;
#elif defined(VERTEX_NORMALS)
                /* a double-sided routine never reads side: FLAT_SHADE takes the
                 * lit side from the face normal. the VN ones compute side all
                 * the same, here from view space and below from the screen */
                side = (c->p.x * (b->p.z * a->p.y - b->p.y * a->p.z) +
                        c->p.y * (b->p.x * a->p.z - b->p.z * a->p.x) +
                        c->p.z * (b->p.y * a->p.x - b->p.x * a->p.y)) *
                       winding;
#endif
            }
#endif
#if !defined(DOUBLE_SIDED) || defined(VERTEX_NORMALS)
#ifdef NEAR_CLIP
            else
#endif
            {
                side = ((b->sx - a->sx) * (c->sy - b->sy) -
                        (b->sy - a->sy) * (c->sx - b->sx)) *
                       winding;
            }
#endif
#ifndef DOUBLE_SIDED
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
                FLAT_SHADE(a, b, c);
#ifdef ENVIRONMENT
                diffuse = njRgbPack(colors);
                specular = njRgbPack(colors + 1);
#else
                if (a->vtype) {
                    njRgbAdd1(a->col.argb[0], colors);
                }
                diffuse = njRgbPack(colors);
#endif
            }
#if !defined(DOUBLE_SIDED) || defined(NEAR_CLIP)
            else if (emitted) {
                EMIT(b, KM_VERTEXPARAM_ENDOFSTRIP);
                drawn += emitted + 1;
                emitted = 0;
            }
#endif
#ifdef NEAR_CLIP
            if (clip && !(a->clip & b->clip & c->clip)) {
                sq = NEAR_CLIP(a, b, c, sq, winding);
            }
#endif
            strip += user;
            prefetch(strip + 3);
            winding = -winding;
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
