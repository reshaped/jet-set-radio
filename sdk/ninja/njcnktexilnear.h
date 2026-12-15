/* the near clip for a strip of textured vertices: it cuts one triangle at the
 * near plane. a source compiles it under the name it gives CNK_NEAR_CLIP, with
 * CNK_LIT for a lit strip. CNK_D8, CNK_VN, CNK_ENV and CNK_DB mean what
 * njcnktexlit.h says. several strip routines can name one clip, an
 * environment-mapped polygon strip's among them */
#include <kamui.h>
#include <machine.h>
#include <sg_xpt.h>

#include "ninja/njcnkbuf.h"

typedef struct {
    NJS_ARGB diffuse;
    NJS_ARGB specular;
} ClipColors;

/* a vertex of the clipped outline. its two colors come first, as floats. then
 * come the 32 bytes EMIT sends, from the last word to the first. no code reads
 * or writes command: EMIT takes its command as an argument. with command the
 * struct is 64 bytes */
typedef struct {
    ClipColors color;
    Uint32 offset, base;
    Float v, u;
    Float ooz, y, x;
    Uint32 command;
} ClipVertex;

#define BACK_FACING(a, b, c)                                                   \
    (((c)->p.x * ((b)->p.z * (a)->p.y - (b)->p.y * (a)->p.z) +                 \
      (c)->p.y * ((b)->p.x * (a)->p.z - (b)->p.z * (a)->p.x) +                 \
      (c)->p.z * ((b)->p.y * (a)->p.x - (b)->p.x * (a)->p.y)) *                \
         winding >=                                                            \
     0.0F)

#ifdef CNK_LIT
#ifdef CNK_DB
#define REVERSE_NORMAL reverse
#else
#define REVERSE_NORMAL 0
#endif
#define LIGHT(index, vertex)                                                   \
    njCalculateChunkLights((NJS_ARGB *)colors[index], &(vertex)->p,            \
                           &(vertex)->v, REVERSE_NORMAL)
#define ADD_COLORS(index, vertex)                                              \
    njRgbAdd2((vertex)->col.argb[0], (vertex)->col.argb[1],                    \
              (NJS_ARGB *)colors[index])
#endif

/* a vertex's row in colors is two ARGB colors, eight floats. DIFFUSE and
 * SPECULAR index each color's first float in the row */
#define DIFFUSE 0
#define SPECULAR 4

#ifdef CNK_D8
#define ZERO_SPECULAR(index)                                                   \
    colors[index][4] = 0.0F;                                                   \
    colors[index][5] = 0.0F;                                                   \
    colors[index][6] = 0.0F;                                                   \
    colors[index][7] = 0.0F
#endif

#define UNPACK(dst, first, src)                                                \
    (dst)[(first) + 0] = (((src) >> 24) & 255) / 255.0F;                       \
    (dst)[(first) + 1] = (((src) >> 16) & 255) / 255.0F;                       \
    (dst)[(first) + 2] = (((src) >> 8) & 255) / 255.0F;                        \
    (dst)[(first) + 3] = ((src) & 255) / 255.0F

#define COPY_COLOR(dst, src)                                                   \
    (dst).a = (src).a;                                                         \
    (dst).r = (src).r;                                                         \
    (dst).g = (src).g;                                                         \
    (dst).b = (src).b

#define INTERP(start, end) ((start) + ((end) - (start)) * t)
#define INTERP_COLOR(dst, first)                                               \
    (dst).a = INTERP(colors[j][first], colors[i][first]);                      \
    (dst).r = INTERP(colors[j][(first) + 1], colors[i][(first) + 1]);          \
    (dst).g = INTERP(colors[j][(first) + 2], colors[i][(first) + 2]);          \
    (dst).b = INTERP(colors[j][(first) + 3], colors[i][(first) + 3])

#define LOAD_COLOR(dst, first)                                                 \
    (dst).a = colors[i][first];                                                \
    (dst).r = colors[i][(first) + 1];                                          \
    (dst).g = colors[i][(first) + 2];                                          \
    (dst).b = colors[i][(first) + 3]

#define EMIT(vertex, cmd)                                                      \
    (vertex).base = njRgbPack(&(vertex).color.diffuse);                        \
    (vertex).offset = njRgbPack(&(vertex).color.specular);                     \
    sq += 8;                                                                   \
    *--sq = (vertex).offset;                                                   \
    *--sq = (vertex).base;                                                     \
    *(Float *)--sq = (vertex).v;                                               \
    *(Float *)--sq = (vertex).u;                                               \
    *(Float *)--sq = (vertex).ooz;                                             \
    *(Float *)--sq = (vertex).y;                                               \
    *(Float *)--sq = (vertex).x;                                               \
    *--sq = (cmd);                                                             \
    prefetch(sq);                                                              \
    sq += 8

/* cut the triangle a, b, c at the near plane, where z is 1. the part beyond
 * the plane is sent from sq as one strip of three or four vertices. it
 * returns the store queue address after the strip. a, b and c must not all lie
 * nearer than the plane. unless the strip is double-sided, a triangle that
 * faces away sends nothing.
 *
 * u0 to t2 are the vertices' UVs, which an environment-mapped strip takes
 * from their normals instead. winding is the triangle's turn in its strip, 1
 * or -1. packed holds a D8 strip's three colors, and lighting says whether to
 * light them */
Uint32 *CNK_NEAR_CLIP(NJS_CNK_VERTEX_BUF *a, NJS_CNK_VERTEX_BUF *b,
                      NJS_CNK_VERTEX_BUF *c, Uint32 *sq
#ifndef CNK_ENV
                      ,
                      Float u0, Float t0, Float u1, Float t1, Float u2, Float t2
#endif
#if !defined(CNK_DB) || defined(CNK_LIT)
                      ,
                      Float winding
#endif
#ifdef CNK_D8
                      ,
                      Uint32 *packed, Int lighting
#endif
)
{
    ClipVertex out[4];
    NJS_CNK_VERTEX_BUF *in[3];
    Float colors[3][8];
    Float uv[3][2];
    register Float scale_x, scale_y, cx, cy;
    register Float x, y, t;
    register Int n, i, j;
#if defined(CNK_LIT) && defined(CNK_DB)
    register Int reverse;
#endif

#ifndef CNK_DB
    if (BACK_FACING(a, b, c)) {
        return sq;
    }
#endif
    in[0] = a;
    in[1] = b;
    in[2] = c;
    scale_x = _nj_screen_.dist * _nj_scr_aspect_x_;
    scale_y = _nj_screen_.dist * _nj_scr_aspect_y_;
    cx = _nj_screen_.cx;
    cy = _nj_screen_.cy;

#if defined(CNK_LIT) && defined(CNK_DB)
    if (BACK_FACING(a, b, c)) {
        reverse = 1;
    } else {
        reverse = 0;
    }
#endif
#ifdef CNK_D8
    /* the three vertices' colors as floats, by the rule njcnktexlit.h's
     * SHADE_VERTEX applies to a D8 strip. a packed color is diffuse only, so
     * an unlit vertex's specular is zero */
#ifdef CNK_ENV
    if (lighting) {
        LIGHT(0, a);
        LIGHT(1, b);
        LIGHT(2, c);
    } else {
        UNPACK(colors[0], DIFFUSE, packed[0]);
        ZERO_SPECULAR(0);
        UNPACK(colors[1], DIFFUSE, packed[1]);
        ZERO_SPECULAR(1);
        UNPACK(colors[2], DIFFUSE, packed[2]);
        ZERO_SPECULAR(2);
    }
#else
    ZERO_SPECULAR(0);
    ZERO_SPECULAR(1);
    ZERO_SPECULAR(2);
    if (!lighting) {
        UNPACK(colors[0], DIFFUSE, packed[0]);
        UNPACK(colors[1], DIFFUSE, packed[1]);
        UNPACK(colors[2], DIFFUSE, packed[2]);
    } else {
        LIGHT(0, a);
        njRgbAdd1(packed[0], (NJS_ARGB *)colors[0]);
        LIGHT(1, b);
        njRgbAdd1(packed[1], (NJS_ARGB *)colors[1]);
        LIGHT(2, c);
        njRgbAdd1(packed[2], (NJS_ARGB *)colors[2]);
    }
#endif
#else
    /* a, b and c must share one vtype: a's decides for all three. a lit
     * strip applies the rule at njcnktexlit.h's SHADE_VERTEX. an unlit strip
     * fills the rows only when a's vtype is set. its loop below tests each
     * vertex's own vtype, and gives a vertex of VTYPE_NO_COLOR the
     * material's colors */
#ifdef CNK_LIT
#if !defined(CNK_ENV) && !defined(CNK_VN)
    if (a->vtype == VTYPE_NO_COLOR)
#endif
    {
        LIGHT(0, a);
        LIGHT(1, b);
        LIGHT(2, c);
    }
#endif
#ifdef CNK_VN
    if (a->vtype) {
        ADD_COLORS(0, a);
        ADD_COLORS(1, b);
        ADD_COLORS(2, c);
    }
#elif !defined(CNK_LIT) || !defined(CNK_ENV)
#ifdef CNK_LIT
    else if (a->vtype == VTYPE_COLOR)
#else
    if (a->vtype)
#endif
    {
        UNPACK(colors[0], DIFFUSE, a->col.argb[0]);
        UNPACK(colors[0], SPECULAR, a->col.argb[1]);
        UNPACK(colors[1], DIFFUSE, b->col.argb[0]);
        UNPACK(colors[1], SPECULAR, b->col.argb[1]);
        UNPACK(colors[2], DIFFUSE, c->col.argb[0]);
        UNPACK(colors[2], SPECULAR, c->col.argb[1]);
    }
#ifdef CNK_LIT
    else
    {
        LIGHT(0, a);
        ADD_COLORS(0, a);
        LIGHT(1, b);
        ADD_COLORS(1, b);
        LIGHT(2, c);
        ADD_COLORS(2, c);
    }
#endif
#endif
#endif

#ifdef CNK_ENV
    uv[0][0] = a->v.x * 0.5F + 0.5F;
    uv[0][1] = a->v.y * 0.5F + 0.5F;
    uv[1][0] = b->v.x * 0.5F + 0.5F;
    uv[1][1] = b->v.y * 0.5F + 0.5F;
    uv[2][0] = c->v.x * 0.5F + 0.5F;
    uv[2][1] = c->v.y * 0.5F + 0.5F;
#else
    uv[0][0] = u0;
    uv[0][1] = t0;
    uv[1][0] = u1;
    uv[1][1] = t1;
    uv[2][0] = u2;
    uv[2][1] = t2;
#endif

    /* clip marks a vertex nearer than the near plane. an edge from in[j] to
     * in[i] with one such end crosses the plane. it gives the outline the
     * point where its z is 1 */
    n = 0;
    j = 2;
    for (i = 0; i < 3; i++) {
        if (in[j]->clip ^ in[i]->clip) {
            t = (1.0F - in[j]->p.z) / (in[i]->p.z - in[j]->p.z);
            x = INTERP(in[j]->p.x, in[i]->p.x);
            y = INTERP(in[j]->p.y, in[i]->p.y);
            out[n].x = x * scale_x + cx;
            out[n].y = y * scale_y + cy;
            out[n].ooz = 1.0F;
            out[n].u = INTERP(uv[j][0], uv[i][0]);
            out[n].v = INTERP(uv[j][1], uv[i][1]);
#ifndef CNK_LIT
            if (in[i]->vtype)
#endif
            {
                INTERP_COLOR(out[n].color.diffuse, DIFFUSE);
                INTERP_COLOR(out[n].color.specular, SPECULAR);
            }
#ifndef CNK_LIT
            else {
                COPY_COLOR(out[n].color.diffuse, _nj_light_material_.diffuse);
                COPY_COLOR(out[n].color.specular, _nj_light_material_.specular);
            }
#endif
            n++;
        }
        if (!in[i]->clip) {
            out[n].x = in[i]->sx;
            out[n].y = in[i]->sy;
            out[n].ooz = in[i]->ooz;
            out[n].u = uv[i][0];
            out[n].v = uv[i][1];
#ifndef CNK_LIT
            if (in[i]->vtype)
#endif
            {
                LOAD_COLOR(out[n].color.diffuse, DIFFUSE);
                LOAD_COLOR(out[n].color.specular, SPECULAR);
            }
#ifndef CNK_LIT
            else {
                COPY_COLOR(out[n].color.diffuse, _nj_light_material_.diffuse);
                COPY_COLOR(out[n].color.specular, _nj_light_material_.specular);
            }
#endif
            n++;
        }
        j = i;
    }

    /* out holds the outline in order. a strip of four sends its last vertex
     * before its third */
    EMIT(out[0], KM_VERTEXPARAM_NORMAL);
    EMIT(out[1], KM_VERTEXPARAM_NORMAL);
    if (n != 3) {
        EMIT(out[3], KM_VERTEXPARAM_NORMAL);
    }
    EMIT(out[2], KM_VERTEXPARAM_ENDOFSTRIP);
    _nj_draw_polygon_ += n;
    return sq;
}
