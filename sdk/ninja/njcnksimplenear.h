#include <kamui.h>
#include <machine.h>
#include "ninja/njcnksimplebuf.h"

/* a corner of the triangle or of its clipped polygon. x, y and ooz are its
 * screen position and 1 / z. vx, vy and vz are its position in view space. a
 * corner beyond z = 1 goes out at its own screen position. only a cut point is
 * projected. color is its intensity, or a D8 vertex's packed ARGB */
typedef struct {
    Float x, y, ooz;
    Float vx, vy, vz;
    Float color;
} ClipVertex;

/* UNPROJECT sets in[i] from vertex, and SET_COLOR its color. a double-sided
 * intensity clip sets color only once it knows the facing */
#define UNPROJECT(i, vertex)                                                   \
    in[i].x = vertex->x;                                                       \
    in[i].y = vertex->y;                                                       \
    in[i].ooz = vertex->ooz;                                                   \
    in[i].vz = vertex->z;                                                      \
    in[i].vx = (vertex->x - cx) * vertex->z * inv_x;                           \
    in[i].vy = (vertex->y - cy) * vertex->z * inv_y;                           \
    SET_COLOR(i, vertex)

#ifdef PACKED_COLOR
#define SET_COLOR(i, vertex) in[i].color = vertex->inten;
#elif defined(DOUBLE_SIDED)
#define SET_COLOR(i, vertex)
#else
#define SET_COLOR(i, vertex)                                                   \
    in[i].color = vertex->inten + ambient;                                     \
    if (in[i].color < ambient)                                                 \
        in[i].color = ambient;
#endif

/* send corner v through the store queue at sq with command. an untextured
 * vertex uses no UVs or offset color. EMIT_CLIPPED leaves words 4, 5 and 7 as
 * they are */
#define EMIT_CLIPPED(v, command)                                               \
    sq += 7;                                                                   \
    *(Float *)--sq = (v).color;                                                \
    sq -= 2;                                                                   \
    *(Float *)--sq = (v).ooz;                                                  \
    *(Float *)--sq = (v).y;                                                    \
    *(Float *)--sq = (v).x;                                                    \
    *--sq = (command);                                                         \
    prefetch(sq);                                                              \
    sq += 8;

/* send the part of triangle a, b, c beyond z = 1 through the store queue at sq,
 * as one strip. it returns the queue address after the strip. at least one of
 * a, b and c must lie beyond z = 1. a single-sided clip sends nothing for a
 * back face. an intensity clip lights a corner with inten plus ambient, never
 * below ambient. a double-sided one lights a back face with ambient minus inten
 * instead. the clip adds the corners it sends to _nj_draw_polygon_. under
 * NJD_CONTROL_3D_DISABLE_NEAR_CLIP it sends nothing */
#if defined(PACKED_COLOR) && defined(DOUBLE_SIDED)
Uint32 *njCnkSimplePolygonD8DbNearClip(NJS_CNK_SIMPLE_BUF *a,
                                       NJS_CNK_SIMPLE_BUF *b,
                                       NJS_CNK_SIMPLE_BUF *c, Uint32 *sq)
#elif defined(PACKED_COLOR)
Uint32 *njCnkSimplePolygonD8NearClip(NJS_CNK_SIMPLE_BUF *a,
                                     NJS_CNK_SIMPLE_BUF *b,
                                     NJS_CNK_SIMPLE_BUF *c, Uint32 *sq,
                                     Float winding)
#elif defined(DOUBLE_SIDED)
Uint32 *njCnkSimplePolygonDbNearClip(NJS_CNK_SIMPLE_BUF *a,
                                     NJS_CNK_SIMPLE_BUF *b,
                                     NJS_CNK_SIMPLE_BUF *c, Uint32 *sq,
                                     Float ambient, Float winding)
#else
Uint32 *njCnkSimplePolygonNearClip(NJS_CNK_SIMPLE_BUF *a, NJS_CNK_SIMPLE_BUF *b,
                                   NJS_CNK_SIMPLE_BUF *c, Uint32 *sq,
                                   Float ambient, Float winding)
#endif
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

    if (_nj_control_3d_flag_ & NJD_CONTROL_3D_DISABLE_NEAR_CLIP) {
        return sq;
    }
    scale_x = _nj_screen_.dist * _nj_scr_aspect_x_;
    scale_y = _nj_screen_.dist * _nj_scr_aspect_y_;
    inv_x = 1.0F / scale_x;
    inv_y = 1.0F / scale_y;
    cx = _nj_screen_.cx;
    cy = _nj_screen_.cy;
    UNPROJECT(0, a)
    UNPROJECT(1, b)
    UNPROJECT(2, c)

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
    } else {
        in[0].color = ambient + a->inten;
        in[1].color = ambient + b->inten;
        in[2].color = ambient + c->inten;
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
     * projected point where it does. the point's color blends its ends'. a D8
     * color blends an 8-bit channel at a time. a corner beyond z = 1 then adds
     * itself */
    n = 0;
    for (i = 0, j = 2; i < 3; j = i++) {
        if ((in[j].vz <= 1.0F) ^ (in[i].vz <= 1.0F)) {
            t = (1.0F - in[j].vz) / (in[i].vz - in[j].vz);
            x = in[j].vx + t * (in[i].vx - in[j].vx);
            y = in[j].vy + t * (in[i].vy - in[j].vy);
            out[n].x = x * scale_x + cx;
            out[n].y = y * scale_y + cy;
            out[n].ooz = 1.0F;

#ifdef PACKED_COLOR
            color = *(Uint32 *)&in[j].color;
            a0 = (color >> 24) & 0xff;
            r0 = (color >> 16) & 0xff;
            g0 = (color >> 8) & 0xff;
            b0 = color & 0xff;
            color = *(Uint32 *)&in[i].color;
            a1 = (color >> 24) & 0xff;
            r1 = (color >> 16) & 0xff;
            g1 = (color >> 8) & 0xff;
            b1 = color & 0xff;
            alpha = a0 + t * (a1 - a0);
            red = r0 + t * (r1 - r0);
            green = g0 + t * (g1 - g0);
            blue = b0 + t * (b1 - b0);
            color = ((Uint32)alpha << 24) | ((Uint32)red << 16) |
                    ((Uint32)green << 8) | (Uint32)blue;
            *(Uint32 *)&out[n].color = color;
#else
            out[n].color = in[j].color + t * (in[i].color - in[j].color);
#endif
            n++;
        }
        if (in[i].vz > 1.0F) {
            out[n].x = in[i].x;
            out[n].y = in[i].y;
            out[n].ooz = in[i].ooz;
            out[n].color = in[i].color;
            n++;
        }
    }
    /* out holds the cut polygon's n corners in order around it, 3 or 4. a strip
     * takes a quad's in the order 0, 1, 3, 2 */
    EMIT_CLIPPED(out[0], KM_VERTEXPARAM_NORMAL)
    EMIT_CLIPPED(out[1], KM_VERTEXPARAM_NORMAL)
    if (n != 3) {
        EMIT_CLIPPED(out[3], KM_VERTEXPARAM_NORMAL)
    }
    EMIT_CLIPPED(out[2], KM_VERTEXPARAM_ENDOFSTRIP)
    _nj_draw_polygon_ += n;
    return sq;
}
