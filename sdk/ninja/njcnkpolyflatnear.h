#include <kamui.h>
#include <machine.h>
#include <sg_xpt.h>

#include "ninja/njcnkflat.h"

typedef struct {
    Uint32 packed;
    Float ooz, y, x;
} ClipVertex;

#define EMIT(v, cmd)                                                           \
    sq += 7;                                                                   \
    *--sq = diffuse;                                                           \
    sq -= 2;                                                                   \
    *(Float *)--sq = (v).ooz;                                                  \
    *(Float *)--sq = (v).y;                                                    \
    *(Float *)--sq = (v).x;                                                    \
    *--sq = (cmd);                                                             \
    prefetch(sq);                                                              \
    sq += 8

/* send the part of triangle a, b, c beyond z = 1 through the store queue at sq,
 * as one strip. it returns the queue address after the strip. a, b and c must
 * not all have clip set. the single-sided routine sends nothing for a back
 * face, which it tells by view space and winding */
#ifdef DOUBLE_SIDED
Uint32 *njCnkPolygonFlatDbNearClip(NJS_CNK_VERTEX_BUF *a, NJS_CNK_VERTEX_BUF *b,
                                   NJS_CNK_VERTEX_BUF *c, Uint32 *sq,
                                   Float winding)
#else
Uint32 *njCnkPolygonFlatNearClip(NJS_CNK_VERTEX_BUF *a, NJS_CNK_VERTEX_BUF *b,
                                 NJS_CNK_VERTEX_BUF *c, Uint32 *sq,
                                 Float winding)
#endif
{
    ClipVertex out[4];
    NJS_CNK_VERTEX_BUF *in[3];
    NJS_ARGB colors[2];
    NJS_POINT3 center;
    NJS_VECTOR normal;
    register Uint32 diffuse;
    register Float scale_x, scale_y, cx, cy;
    register Float x, y, t;
    register Int n, i, j;
#ifdef DOUBLE_SIDED
    register Int reverse;
#endif

#ifndef DOUBLE_SIDED
    if ((c->p.x * (b->p.z * a->p.y - b->p.y * a->p.z) +
         c->p.y * (b->p.x * a->p.z - b->p.z * a->p.x) +
         c->p.z * (b->p.y * a->p.x - b->p.x * a->p.y)) *
            winding >=
        0.0F) {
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

    /* the cut polygon goes out in the whole triangle's color, lit at its
     * centroid. a's own color adds to it where a has one */
    FLAT_SHADE(a, b, c);
    if (a->vtype) {
        njRgbAdd1(a->col.argb[0], colors);
    }
    diffuse = njRgbPack(colors);

    n = 0;
    j = 2;
    for (i = 0; i < 3; i++) {
        if (in[j]->clip ^ in[i]->clip) {
            t = (1.0F - in[j]->p.z) / (in[i]->p.z - in[j]->p.z);
            x = in[j]->p.x + t * (in[i]->p.x - in[j]->p.x);
            y = in[j]->p.y + t * (in[i]->p.y - in[j]->p.y);
            out[n].x = x * scale_x + cx;
            out[n].y = y * scale_y + cy;
            out[n].ooz = 1.0F;
            n++;
        }
        if (!in[i]->clip) {
            out[n].x = in[i]->sx;
            out[n].y = in[i]->sy;
            out[n].ooz = in[i]->ooz;
            n++;
        }
        j = i;
    }
    /* out holds the cut polygon's n corners in order around it, 3 or 4. a strip
     * takes a quad's in the order 0, 1, 3, 2 */
    EMIT(out[0], KM_VERTEXPARAM_NORMAL);
    EMIT(out[1], KM_VERTEXPARAM_NORMAL);
    if (n != 3) {
        EMIT(out[3], KM_VERTEXPARAM_NORMAL);
    }
    EMIT(out[2], KM_VERTEXPARAM_ENDOFSTRIP);
    _nj_draw_polygon_ += n;
    return sq;
}
