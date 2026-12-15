#include <kamui.h>
#include <machine.h>
#include <sg_xpt.h>

#include "ninja/njcnkstrip.h"

/* LIGHT lights a vertex by its normal, or with REVERSE_NORMAL set by the
 * normal reversed. a double-sided routine sets reverse for a back-facing
 * triangle. a single-sided routine draws no back-facing triangle */
#ifdef DOUBLE_SIDED
#define REVERSE_NORMAL reverse
#else
#define REVERSE_NORMAL 0
#endif
#define LIGHT(vertex)                                                          \
    njCalculateChunkLights((NJS_ARGB *)light, &(vertex)->p, &(vertex)->v,      \
                           REVERSE_NORMAL)

#ifdef PACKED_COLORS
/* a D8 strip follows each vertex's index with its color. the color is a packed
 * ARGB word, as two Sint16s with the low half first. READ_COLOR(i) reads it
 * into packed[i], 0 to 2 for a, b and c. where lighting is 0, a vertex goes out
 * in that color. where it is set, the color adds to the light, or with
 * ENVIRONMENT the light replaces it. some variants read c's color before the
 * facing test, and others after it. the results are the same */
#define READ_COLOR(index)                                                      \
    {                                                                          \
        register Uint32 lo = (Uint16) * strip++;                               \
        packed[index] = lo | ((Uint32)(Uint16) * strip++ << 16);               \
    }
#define PREFETCH_ATTRIBUTES(pos)
#ifdef ENVIRONMENT
#define SHADE(vertex, index)                                                   \
    if (!lighting) {                                                           \
        color = packed[index];                                                 \
        offset = 0;                                                            \
    } else {                                                                   \
        LIGHT(vertex);                                                         \
        color = njRgbPack(light);                                              \
        offset = njRgbPack(light + 1);                                         \
    }
#else
#define SHADE(vertex, index)                                                   \
    if (!lighting) {                                                           \
        color = packed[index];                                                 \
    } else {                                                                   \
        LIGHT(vertex);                                                         \
        njRgbAdd1(packed[index], light);                                       \
        color = njRgbPack(light);                                              \
    }
#endif
#else
#define READ_COLOR(index)
#define PREFETCH_ATTRIBUTES(pos) prefetch(pos + 8)
#ifdef ENVIRONMENT
/* with ENVIRONMENT, a vertex goes out in the diffuse light. light[1], the
 * specular light, is its offset color */
#define SHADE(vertex, index)                                                   \
    LIGHT(vertex);                                                             \
    color = njRgbPack(light);                                                  \
    offset = njRgbPack(light + 1)
#elif defined(VERTEX_NORMALS)
#define SHADE(vertex, index)                                                   \
    LIGHT(vertex);                                                             \
    if ((vertex)->vtype) {                                                     \
        njRgbAdd1((vertex)->col.argb[0], light);                               \
    }                                                                          \
    color = njRgbPack(light)
#else
#define SHADE(vertex, index)                                                   \
    if ((vertex)->vtype == VTYPE_NO_COLOR) {                                   \
        LIGHT(vertex);                                                         \
        color = njRgbPack(light);                                              \
    } else if ((vertex)->vtype == VTYPE_COLOR) {                               \
        color = (vertex)->col.argb[0];                                         \
    } else {                                                                   \
        LIGHT(vertex);                                                         \
        njRgbAdd1((vertex)->col.argb[0], light);                               \
        color = njRgbPack(light);                                              \
    }
#endif
#endif

#ifdef ENVIRONMENT
#define WRITE_COLOR(vertex)                                                    \
    u = (vertex)->v.x * 0.5F + 0.5F;                                           \
    v = (vertex)->v.y * 0.5F + 0.5F;                                           \
    sq += 8;                                                                   \
    *--sq = offset;                                                            \
    *--sq = color;                                                             \
    *(Float *)--sq = v;                                                        \
    *(Float *)--sq = u
#else
#define WRITE_COLOR(vertex)                                                    \
    sq += 7;                                                                   \
    *--sq = color;                                                             \
    sq -= 2
#endif

#define EMIT(vertex, index, command)                                           \
    {                                                                          \
        register Float *pos;                                                   \
        register Float x, y, z;                                                \
        register Uint32 color, offset;                                         \
        register Float u, v;                                                   \
        pos = (Float *)(vertex);                                               \
        PREFETCH_ATTRIBUTES(pos);                                              \
        pos++;                                                                 \
        x = *pos++;                                                            \
        y = *pos++;                                                            \
        z = *pos;                                                              \
        SHADE(vertex, index);                                                  \
        WRITE_COLOR(vertex);                                                   \
        *(Float *)--sq = z;                                                    \
        *(Float *)--sq = y;                                                    \
        *(Float *)--sq = x;                                                    \
        *--sq = command;                                                       \
        prefetch(sq);                                                          \
        sq += 8;                                                               \
    }

#ifdef NEAR_CLIP
Uint32 *NEAR_CLIP(NJS_CNK_VERTEX_BUF *a, NJS_CNK_VERTEX_BUF *b,
                  NJS_CNK_VERTEX_BUF *c, Uint32 *sq, Float winding
#ifdef PACKED_COLORS
                  ,
                  Uint32 *packed, Int lighting
#endif
);
#endif

Uint32 *POLYGON_NAME(Sint16 *strip, NJS_CNK_VERTEX_BUF *vertices, Uint32 strips,
                     Uint32 *sq
#ifdef PACKED_COLORS
                     ,
                     Int lighting
#endif
)
{
#ifdef PACKED_COLORS
    Uint32 packed[3];
#endif
    NJS_ARGB light[2];
#ifdef VERTEX_NORMALS
    NJS_VECTOR vertex_normal;
#endif
    register NJS_CNK_VERTEX_BUF *a, *b, *c;
    register Int n, emitted, drawn, tested;
    register Uint32 user;
    register Float winding, side;
#ifdef NEAR_CLIP
    register Int clip;
#endif
#ifdef DOUBLE_SIDED
    register Int reverse;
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
        READ_COLOR(0);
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
        READ_COLOR(1);
        do {
            READ_VERTEX(c);
            prefetch(c);
#if defined(NEAR_CLIP) || !defined(DOUBLE_SIDED) || defined(ENVIRONMENT)
            READ_COLOR(2);
#endif
#ifdef NEAR_CLIP
            clip = 0;
            if (a->clip || b->clip || c->clip) {
                clip = 1;
#ifdef DOUBLE_SIDED
                /* side is the facing test's value, negative for a front face. a
                 * vertex with clip set may lie at or behind z = 0. its screen
                 * position then means nothing. so a clipped triangle takes side
                 * from the triple product of its positions in view space */
                side = (c->p.x * (b->p.z * a->p.y - b->p.y * a->p.z) +
                        c->p.y * (b->p.x * a->p.z - b->p.z * a->p.x) +
                        c->p.z * (b->p.y * a->p.x - b->p.x * a->p.y)) *
                       winding;
#else
                side = 1.0F;
#endif
            } else
#endif
            {
                side = ((b->sx - a->sx) * (c->sy - b->sy) -
                        (b->sy - a->sy) * (c->sx - b->sx)) *
                       winding;
            }
#ifdef DOUBLE_SIDED
#if !defined(NEAR_CLIP) && !defined(ENVIRONMENT)
            READ_COLOR(2);
#endif
            if (side < 0.0F) {
                reverse = 0;
            } else {
                reverse = 1;
            }
#ifdef NEAR_CLIP
            if (!clip)
#endif
#else
            if (side < 0.0F)
#endif
            {
                if (!emitted) {
                    EMIT(a, 0, KM_VERTEXPARAM_NORMAL);
                    emitted++;
                }
                EMIT(b, 1, KM_VERTEXPARAM_NORMAL);
                emitted++;
            }
#if !defined(DOUBLE_SIDED) || defined(NEAR_CLIP)
            else if (emitted) {
                EMIT(b, 1, KM_VERTEXPARAM_ENDOFSTRIP);
                drawn += emitted + 1;
                emitted = 0;
            }
#endif
#ifdef NEAR_CLIP
            if (clip && !(a->clip & b->clip & c->clip)) {
#ifdef PACKED_COLORS
                sq = NEAR_CLIP(a, b, c, sq, winding, packed, lighting);
#else
                sq = NEAR_CLIP(a, b, c, sq, winding);
#endif
            }
#endif
            strip += user;
            prefetch(strip + 3);
            winding = -winding;
            a = b;
            b = c;
#ifdef PACKED_COLORS
            /* @bug njCnkPolygonD8EnvClip doesn't move packed's colors down a
             * slot as a and b move on. so past a strip's first triangle, a
             * and b keep the colors of its first two vertices. an unlit strip
             * sends them in those colors, and NEAR_CLIP takes them too */
#if !defined(ENVIRONMENT) || !defined(NEAR_CLIP) || defined(DOUBLE_SIDED)
            packed[0] = packed[1];
            packed[1] = packed[2];
#endif
#endif
        } while (--n);
        if (emitted) {
            EMIT(c, 2, KM_VERTEXPARAM_ENDOFSTRIP);
            drawn += emitted + 1;
        }
    } while (--strips);
    _nj_draw_polygon_ += drawn;
    _nj_calc_polygon_ += tested;
    return sq;
}
