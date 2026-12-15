#include "ninja/njcnksimpletexd8db.h"

/* a corner of the triangle or of its clipped polygon. x, y and ooz are its
 * screen position and 1 / z. vx, vy and vz are its position in view space. a
 * corner beyond z = 1 goes out at its own screen position. only a cut point is
 * projected. color and specular are its intensities, or a D8 vertex's packed
 * ARGB colors */
typedef struct {
    Float x, y, ooz;
    Float vx, vy, vz;
    Float u, v;
    Float color, specular;
} ClipVertex;

/* SET_LIGHT gives in[i] its colors. a double-sided intensity clip sets them
 * only once it knows the facing. a bump clip leaves them unset, as
 * OUTPUT_LIGHT sends its own */
#ifdef PACKED_COLOR
#define SET_LIGHT(i, vertex)                                                   \
    in[i].color = vertex->inten;                                               \
    in[i].specular = vertex->spec;
#elif defined(DOUBLE_SIDED) || defined(BUMP)
#define SET_LIGHT(i, vertex)
#else
#define SET_LIGHT(i, vertex)                                                   \
    in[i].color = vertex->inten + ambient;                                     \
    if (in[i].color < ambient)                                                 \
        in[i].color = ambient;                                                 \
    in[i].specular = vertex->spec;
#endif

#define UNPROJECT(i, vertex, texU, texV)                                       \
    {                                                                          \
        in[i].x = vertex->x;                                                   \
        in[i].y = vertex->y;                                                   \
        in[i].ooz = vertex->ooz;                                               \
        in[i].vz = vertex->z;                                                  \
        in[i].vx = (vertex->x - cx) * vertex->z * inv_x;                       \
        in[i].vy = (vertex->y - cy) * vertex->z * inv_y;                       \
        SET_LIGHT(i, vertex)                                                   \
        in[i].u = (texU);                                                      \
        in[i].v = (texV);                                                      \
    }

/* OUTPUT_LIGHT stores a corner's two colors in words 6 and 7. a bump clip sends
 * every corner with bump_color and bump_light. njCnkSimpleTextureBumpClip sets
 * them once for all its strips */
#ifdef BUMP
#define OUTPUT_LIGHT(pt)                                                       \
    *--sq = bump_light;                                                        \
    *--sq = bump_color;
#else
#define OUTPUT_LIGHT(pt)                                                       \
    *(Float *)--sq = (pt).specular;                                            \
    *(Float *)--sq = (pt).color;
#endif

#define EMIT_CLIPPED(pt, command)                                              \
    {                                                                          \
        sq += 8;                                                               \
        OUTPUT_LIGHT(pt)                                                       \
        *(Float *)--sq = (pt).v;                                               \
        *(Float *)--sq = (pt).u;                                               \
        *(Float *)--sq = (pt).ooz;                                             \
        *(Float *)--sq = (pt).y;                                               \
        *(Float *)--sq = (pt).x;                                               \
        *--sq = (command);                                                     \
        prefetch(sq);                                                          \
        sq += 8;                                                               \
    }

/* send the part of triangle a, b, c beyond z = 1 through the store queue at sq,
 * as one strip. it returns the queue address after the strip. at least one of
 * a, b and c must lie beyond z = 1. u0 to v2 are the corners' UVs, which an
 * environment-mapped clip makes from nx and ny instead. a single-sided clip
 * sends nothing for a back face. an intensity clip, but for the bump one,
 * lights a corner with inten plus ambient, never below ambient. a double-sided
 * one lights a back face with ambient minus inten, and spec negated. a
 * double-sided D8 clip has no facing to test, and takes no winding. the clip
 * adds the corners it sends to _nj_draw_polygon_. under
 * NJD_CONTROL_3D_DISABLE_NEAR_CLIP it sends nothing */
Uint32 *CLIP_TEXTURE(NJS_CNK_SIMPLE_BUF *a, NJS_CNK_SIMPLE_BUF *b,
                     NJS_CNK_SIMPLE_BUF *c, Uint32 *sq
#ifndef ENVIRONMENT
                     ,
                     Float u0, Float v0, Float u1, Float v1, Float u2, Float v2
#endif
#ifndef PACKED_COLOR
                     ,
                     Float ambient
#endif
#if !defined(DOUBLE_SIDED) || !defined(PACKED_COLOR)
                     ,
                     Float winding
#endif
)
{
    ClipVertex in[3], out[4];
    register Float cx, cy, scale_x, scale_y, inv_x, inv_y;
    register Float x, y, t;
#ifdef PACKED_COLOR
    register Float a0, r0, g0, b0, a1, r1, g1, b1;
    register Float alpha, red, green, blue;
    register Uint32 color;
#endif
    register Int n, i, j;
#ifdef ENVIRONMENT
    register Float offset_u, offset_v;
#endif

    if (_nj_control_3d_flag_ & NJD_CONTROL_3D_DISABLE_NEAR_CLIP) {
        return sq;
    }
#ifdef ENVIRONMENT
    if (_nj_control_3d_flag_ & NJD_CONTROL_3D_ENV_UV_SCROLL) {
        offset_u = _nj_uv_scroll_u_ + 0.5F;
        offset_v = _nj_uv_scroll_v_ + 0.5F;
    } else {
        offset_v = offset_u = 0.5F;
    }
#endif
    scale_x = _nj_screen_.dist * _nj_scr_aspect_x_;
    scale_y = _nj_screen_.dist * _nj_scr_aspect_y_;
    inv_x = 1.0F / scale_x;
    inv_y = 1.0F / scale_y;
    cx = _nj_screen_.cx;
    cy = _nj_screen_.cy;
#ifdef ENVIRONMENT
    UNPROJECT(0, a, a->nx * 0.5F + offset_u, a->ny * 0.5F + offset_v);
    UNPROJECT(1, b, b->nx * 0.5F + offset_u, b->ny * 0.5F + offset_v);
    UNPROJECT(2, c, c->nx * 0.5F + offset_u, c->ny * 0.5F + offset_v);
#else
    UNPROJECT(0, a, u0, v0);
    UNPROJECT(1, b, u1, v1);
    UNPROJECT(2, c, u2, v2);
#endif

#if !defined(DOUBLE_SIDED) || !defined(PACKED_COLOR)
    /* a vertex nearer than z = 1 may lie at or behind z = 0. its screen
     * position then can't give the triangle's facing. so a strip routine runs
     * no facing test on a triangle that reaches z = 1. the clip tests it in
     * view space instead. there a front face is one whose determinant of a, b
     * and c, times winding, is below 0 */
    if ((in[2].vx * (in[1].vz * in[0].vy - in[1].vy * in[0].vz) +
         in[2].vy * (in[1].vx * in[0].vz - in[1].vz * in[0].vx) +
         in[2].vz * (in[1].vy * in[0].vx - in[1].vx * in[0].vy)) *
            winding >=
        0.0F) {
#ifdef DOUBLE_SIDED
        in[0].color = ambient - a->inten;
        in[1].color = ambient - b->inten;
        in[2].color = ambient - c->inten;
        in[0].specular = -a->spec;
        in[1].specular = -b->spec;
        in[2].specular = -c->spec;
    } else {
        in[0].color = ambient + a->inten;
        in[1].color = ambient + b->inten;
        in[2].color = ambient + c->inten;
        in[0].specular = a->spec;
        in[1].specular = b->spec;
        in[2].specular = c->spec;
    }
    if (in[0].color < ambient) {
        in[0].color = ambient;
    }
    if (in[1].color < ambient) {
        in[1].color = ambient;
    }
    if (in[2].color < ambient) {
        in[2].color = ambient;
    }
#else
        return sq;
    }
#endif
#endif

    /* walk the edges c-a, a-b and b-c. an edge that crosses z = 1 adds the
     * projected point where it does. the point's UV and colors blend its ends'.
     * a D8 color blends an 8-bit channel at a time, and a bump clip blends no
     * colors. a corner beyond z = 1 then adds itself */
    n = 0;
    for (j = 2, i = 0; i < 3; j = i++) {
        if ((in[j].vz <= 1.0F) ^ (in[i].vz <= 1.0F)) {
            t = (1.0F - in[j].vz) / (in[i].vz - in[j].vz);
            x = (in[j].vx + (in[i].vx - in[j].vx) * t) * scale_x + cx;
            y = (in[j].vy + (in[i].vy - in[j].vy) * t) * scale_y + cy;
            out[n].x = x;
            out[n].y = y;
            out[n].ooz = 1.0F;

            out[n].u = in[j].u + t * (in[i].u - in[j].u);
            out[n].v = in[j].v + t * (in[i].v - in[j].v);

#ifdef PACKED_COLOR
            INTERPOLATE_ARGB(color);
            INTERPOLATE_ARGB(specular);
#elif !defined(BUMP)
            out[n].color = in[j].color + t * (in[i].color - in[j].color);
            out[n].specular =
                in[j].specular + t * (in[i].specular - in[j].specular);
#endif
            n++;
        }
        if (in[i].vz > 1.0F) {
            x = in[i].x;
            y = in[i].y;
            out[n].x = x;
            out[n].y = y;
            out[n].ooz = in[i].ooz;
            out[n].u = in[i].u;
            out[n].v = in[i].v;
#ifndef BUMP
            out[n].color = in[i].color;
            out[n].specular = in[i].specular;
#endif
            n++;
        }
    }
    /* out holds the cut polygon's n corners in order around it, 3 or 4. a strip
     * takes a quad's in the order 0, 1, 3, 2 */
    EMIT_CLIPPED(out[0], KM_VERTEXPARAM_NORMAL);
    EMIT_CLIPPED(out[1], KM_VERTEXPARAM_NORMAL);
    if (n != 3) {
        EMIT_CLIPPED(out[3], KM_VERTEXPARAM_NORMAL);
    }
    EMIT_CLIPPED(out[2], KM_VERTEXPARAM_ENDOFSTRIP);
    _nj_draw_polygon_ += n;
    return sq;
}
