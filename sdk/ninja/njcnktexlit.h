/* a lit textured strip routine, compiled once for each kind of strip. the
 * including source names the routine as CNK_TEXTURE, and its near clip as
 * CNK_NEAR_CLIP if it clips. a CNK_D8 strip carries a packed color for each
 * vertex, and a CNK_VN strip a normal. CNK_ENV maps the texture by the
 * vertices' normals. CNK_DB draws both faces */
#define CNK_LIT
#include "ninja/njcnktex.h"

/* a double-sided strip lights a triangle that faces away by its reversed
 * normals. reverse is CNK_TEXTURE's flag for such a triangle */
#ifdef CNK_DB
#define REVERSE_NORMAL reverse
#else
#define REVERSE_NORMAL 0
#endif
#define LIGHT(vertex)                                                          \
    njCalculateChunkLights((NJS_ARGB *)light, &(vertex)->p, &(vertex)->v,      \
                           REVERSE_NORMAL)

#ifdef CNK_D8
/* a D8 strip has a packed ARGB color after each vertex's UV pair. the color
 * is two 16-bit words, low half first. lo holds the first, so that the two
 * reads through p++ come in order */
#define READ_D8(index)                                                         \
    {                                                                          \
        register Uint32 lo;                                                    \
        lo = (Uint16) * p++;                                                   \
        packed[index] = lo | ((Uint32)(Uint16) * p++ << 16);                   \
    }

/* a lit vertex of an environment-mapped strip takes the lights' colors
 * alone. any other strip adds the vertex's packed color to their diffuse */
#ifdef CNK_ENV
#define ADD_STRIP_COLOR(index)
#else
#define ADD_STRIP_COLOR(index) njRgbAdd1(packed[index], light)
#endif

#define SHADE_VERTEX(index, vertex)                                            \
    if (!lighting) {                                                           \
        base = packed[index];                                                  \
        offset = 0;                                                            \
    } else {                                                                   \
        LIGHT(vertex);                                                         \
        ADD_STRIP_COLOR(index);                                                \
        base = njRgbPack(light);                                               \
        offset = njRgbPack(light + 1);                                         \
    }
#else
#define READ_D8(index)

/* a VN strip lights every vertex, and adds the colors of any vtype but
 * VTYPE_NO_COLOR. an environment-mapped strip lights every vertex and adds
 * none */
#ifdef CNK_ENV
#define SHADE_VERTEX(index, vertex)                                            \
    LIGHT(vertex);                                                             \
    base = njRgbPack(light);                                                   \
    offset = njRgbPack(light + 1)
#elif defined(CNK_VN)
#define SHADE_VERTEX(index, vertex)                                            \
    LIGHT(vertex);                                                             \
    if ((vertex)->vtype) {                                                     \
        njRgbAdd2((vertex)->col.argb[0], (vertex)->col.argb[1], light);        \
    }                                                                          \
    base = njRgbPack(light);                                                   \
    offset = njRgbPack(light + 1)
#else
#define SHADE_VERTEX(index, vertex)                                            \
    if ((vertex)->vtype == VTYPE_NO_COLOR) {                                   \
        LIGHT(vertex);                                                         \
        base = njRgbPack(light);                                               \
        offset = njRgbPack(light + 1);                                         \
    } else if ((vertex)->vtype == VTYPE_COLOR) {                               \
        base = (vertex)->col.argb[0];                                          \
        offset = (vertex)->col.argb[1];                                        \
    } else {                                                                   \
        LIGHT(vertex);                                                         \
        njRgbAdd2((vertex)->col.argb[0], (vertex)->col.argb[1], light);        \
        base = njRgbPack(light);                                               \
        offset = njRgbPack(light + 1);                                         \
    }
#endif
#endif

#ifdef CNK_NEAR_CLIP
Uint32 *CNK_NEAR_CLIP(NJS_CNK_VERTEX_BUF *a, NJS_CNK_VERTEX_BUF *b,
                      NJS_CNK_VERTEX_BUF *c, Uint32 *sq,
#ifndef CNK_ENV
                      Float u0, Float t0, Float u1, Float t1, Float u2,
                      Float t2,
#endif
                      Float winding
#ifdef CNK_D8
                      ,
                      Uint32 *packed, Int lighting
#endif
);
#endif

/* send the strips as a StripUV routine does, or under CNK_D8 as a StripUVD8
 * one. scale turns a strip's UV words into coordinates. a D8 strip is lit only
 * when lighting is set */
Uint32 *CNK_TEXTURE(Sint16 *p, NJS_CNK_VERTEX_BUF *vb, Uint32 strips,
                    Uint32 *sq, Float scale
#ifdef CNK_D8
                    ,
                    Int lighting
#endif
)
{
#ifdef CNK_D8
    Uint32 packed[3];
#endif
    NJS_ARGB light[2];
#ifdef CNK_VN
    NJS_VECTOR strip_normal;
#endif
    register NJS_CNK_VERTEX_BUF *v0, *v1, *v2;
#ifndef CNK_ENV
    register Float u0, t0, u1, t1, u2, t2;
#endif
    register Float winding, side;
#ifdef CNK_DB
    register Int reverse;
#endif
    register Int n, emitted, calc, draw;
    register Uint32 user;
#ifdef CNK_NEAR_CLIP
    register Int clip;
#endif

    prefetch(p + 3);
    user = (strips >> 14) & 3;
    strips &= 0x3fff;
    draw = 0;
    calc = 0;
    do {
        n = *p++;
        v0 = &vb[*p++];
        prefetch(v0);
        winding = 1.0F;
        if (n < 0) {
            n = -n;
            winding = -1.0F;
        }
        calc += n;
        n -= 2;
        emitted = 0;
        READ_UV(u0, t0);
        READ_D8(0);
        READ_NORMAL(v0);
        v1 = &vb[*p++];
        prefetch(v1);
        READ_UV(u1, t1);
        READ_D8(1);
        READ_NORMAL(v1);
        do {
            v2 = &vb[*p++];
            prefetch(v2);
#if defined(CNK_D8) && defined(CNK_DB) && defined(CNK_ENV) &&                  \
    defined(CNK_NEAR_CLIP)
            /* @bug in the D8, double-sided, environment-mapped routine that
             * clips, the color of a strip's third vertex and of each one after
             * is read from its UV pair, and the color itself is skipped. the
             * first two vertices' colors are read after their UV pairs */
            READ_D8(2);
            READ_UV(u2, t2);
#else
            READ_UV(u2, t2);
            READ_D8(2);
#endif
#ifdef CNK_NEAR_CLIP
            /* a triangle with a vertex nearer than the near plane leaves the
             * strip, which ends before it. a double-sided strip takes such a
             * triangle's facing from its view-space positions, not its screen
             * positions */
            clip = 0;
            if (v0->clip || v1->clip || v2->clip) {
                clip = 1;
#ifdef CNK_DB
                side = (v2->p.x * (v1->p.z * v0->p.y - v1->p.y * v0->p.z) +
                        v2->p.y * (v1->p.x * v0->p.z - v1->p.z * v0->p.x) +
                        v2->p.z * (v1->p.y * v0->p.x - v1->p.x * v0->p.y)) *
                       winding;
#else
                side = 1.0F;
#endif
            } else
#endif
            {
                side = ((v1->sx - v0->sx) * (v2->sy - v1->sy) -
                        (v1->sy - v0->sy) * (v2->sx - v1->sx)) *
                       winding;
            }
            READ_NORMAL(v2);
#ifdef CNK_DB
            if (side < 0.0F) {
                reverse = 0;
            } else {
                reverse = 1;
            }
#ifdef CNK_NEAR_CLIP
            if (!clip)
#endif
#else
            if (side < 0.0F)
#endif
            {
                if (!emitted) {
                    EMIT_VERTEX(0, v0, u0, t0, KM_VERTEXPARAM_NORMAL);
                }
                EMIT_VERTEX(1, v1, u1, t1, KM_VERTEXPARAM_NORMAL);
            }
#if !defined(CNK_DB) || defined(CNK_NEAR_CLIP)
            else if (emitted) {
                WRITE_VERTEX(1, v1, u1, t1, KM_VERTEXPARAM_ENDOFSTRIP);
                draw += emitted + 1;
                emitted = 0;
            }
#endif
#ifdef CNK_NEAR_CLIP
            /* a triangle wholly nearer than the near plane is dropped. one
             * that crosses the plane goes to CNK_NEAR_CLIP */
            if (clip && !(v0->clip & v1->clip & v2->clip)) {
                sq = CNK_NEAR_CLIP(v0, v1, v2, sq,
#ifndef CNK_ENV
                                   u0, t0, u1, t1, u2, t2,
#endif
                                   winding
#ifdef CNK_D8
                                   ,
                                   packed, lighting
#endif
                );
            }
#endif
            p += user;
            prefetch(p + 3);
            winding = -winding;
            v0 = v1;
            v1 = v2;
#ifndef CNK_ENV
            u0 = u1;
            t0 = t1;
            u1 = u2;
            t1 = t2;
#endif
#ifdef CNK_D8
            packed[0] = packed[1];
            packed[1] = packed[2];
#endif
        } while (--n);
        if (emitted) {
            WRITE_VERTEX(2, v2, u2, t2, KM_VERTEXPARAM_ENDOFSTRIP);
            draw += emitted + 1;
        }
    } while (--strips);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return sq;
}
