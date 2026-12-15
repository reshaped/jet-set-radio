#include <kamui.h>
#include <machine.h>
#include <sg_xpt.h>

#include "ninja/njcnkflat.h"

/* a corner of the clipped polygon, its fields in the reverse of a vertex
 * packet's word order. EMIT sends every corner in the face's one diffuse and
 * specular, so offset, base and command go unread */
typedef struct {
    Uint32 offset, base;
    Float v, u;
    Float ooz, y, x;
    Uint32 command;
} ClipVertex;

#define INTERP(start, end) ((start) + ((end) - (start)) * t)
#define EMIT(vertex, cmd)                                                      \
    sq += 8;                                                                   \
    *--sq = specular;                                                          \
    *--sq = diffuse;                                                           \
    *(Float *)--sq = (vertex).v;                                               \
    *(Float *)--sq = (vertex).u;                                               \
    *(Float *)--sq = (vertex).ooz;                                             \
    *(Float *)--sq = (vertex).y;                                               \
    *(Float *)--sq = (vertex).x;                                               \
    *--sq = (cmd);                                                             \
    prefetch(sq);                                                              \
    sq += 8

/* send the part of triangle a, b, c beyond z = 1 through the store queue at sq,
 * as one strip in the face's colors. it returns the queue address after the
 * strip. a, b and c must not all have clip set. u0 to t2 are the corners' UVs,
 * which an environment-mapped clip makes from their normals instead. a
 * single-sided clip sends nothing for a back face, which it tells by view space
 * and winding. a double-sided clip leaves winding unread. the clip adds the
 * corners it sends to _nj_draw_polygon_ */
Uint32 *CNK_NEAR_CLIP(NJS_CNK_VERTEX_BUF *a, NJS_CNK_VERTEX_BUF *b,
                      NJS_CNK_VERTEX_BUF *c, Uint32 *sq
#ifndef CNK_ENV
                      ,
                      Float u0, Float t0, Float u1, Float t1, Float u2, Float t2
#endif
                      ,
                      Float winding)
{
    ClipVertex out[4];
    NJS_CNK_VERTEX_BUF *in[3];
    NJS_ARGB colors[2];
    Float uv[3][2];
    NJS_POINT3 center;
    NJS_VECTOR normal;
    register Uint32 diffuse, specular;
    register Float scale_x, scale_y, cx, cy;
    register Float x, y, t;
    register Int n, i, j;
#ifdef CNK_DB
    register Int reverse;
#endif

#ifndef CNK_DB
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

#if defined(CNK_ENV) && !defined(CNK_DB)
    /* the single-sided environment-mapped clip reverses the normal by its z,
     * as FLAT_SHADE does for a double-sided one. the other single-sided clips
     * reverse it by winding. a back face never gets here */
    FLAT_FACE(a, b, c);
    if (normal.z < 0.0F) {
        njCalculateChunkLights((NJS_ARGB *)colors, &center, &normal, 0);
    } else {
        njCalculateChunkLights((NJS_ARGB *)colors, &center, &normal, 1);
    }
#else
    FLAT_SHADE(a, b, c);
#endif
#ifndef CNK_ENV
    if (a->vtype) {
        njRgbAdd2(a->col.argb[0], a->col.argb[1], colors);
    }
#endif
    diffuse = njRgbPack(colors);
    specular = njRgbPack(colors + 1);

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

    /* walk the edges c-a, a-b and b-c. an edge that crosses z = 1 adds the
     * projected point where it does. the point's UV blends its ends'. a corner
     * beyond z = 1 then adds itself */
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
            n++;
        }
        if (!in[i]->clip) {
            out[n].x = in[i]->sx;
            out[n].y = in[i]->sy;
            out[n].ooz = in[i]->ooz;
            out[n].u = uv[i][0];
            out[n].v = uv[i][1];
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
