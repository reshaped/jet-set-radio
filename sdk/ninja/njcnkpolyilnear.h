#include "ninja/njcnkpolyclip.h"

/* send the part of triangle a, b, c beyond z = 1 through the store queue at sq,
 * as one strip. it returns the queue address after the strip. a, b and c must
 * not all have clip set. the single-sided routine sends nothing for a back
 * face, which it tells by view space and winding */
#ifdef DOUBLE_SIDED
Uint32 *njCnkPolygonILDbNearClip(NJS_CNK_VERTEX_BUF *a, NJS_CNK_VERTEX_BUF *b,
                                 NJS_CNK_VERTEX_BUF *c, Uint32 *sq)
#else
Uint32 *njCnkPolygonILNearClip(NJS_CNK_VERTEX_BUF *a, NJS_CNK_VERTEX_BUF *b,
                               NJS_CNK_VERTEX_BUF *c, Uint32 *sq, Float winding)
#endif
{
    ClipVertex out[4];
    NJS_CNK_VERTEX_BUF *in[3];
    /* colors[i][0] is vertex i's color. colors[i][1] goes unread */
    NJS_ARGB colors[3][2];
    register Float scale_x, scale_y, cx, cy;
    register Float x, y, t;
    register Int n, i, j;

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

    /* @bug each vertex's color belongs in its col.argb[0]. a's is read from
     * there, but b's from col.argb[1], its offset color, and c's from
     * NinjaFlag */
    if (a->vtype) {
        UNPACK(colors[0], a->col.argb[0]);
        UNPACK(colors[1], b->col.argb[1]);
        UNPACK(colors[2], (Uint32)c->NinjaFlag);
    }
    /* walk the edges c-a, a-b and b-c. an edge that crosses z = 1 adds the
     * projected point where it does. that point blends its ends' colors. a
     * vertex beyond z = 1 adds itself. either takes the material's diffuse
     * where in[i]'s vtype is VTYPE_NO_COLOR */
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
            if (in[i]->vtype) {
                BLEND_COLOR(out[n].color, colors[j][0], colors[i][0]);
            } else {
                COPY_COLOR(out[n].color, _nj_light_material_.diffuse);
            }
            n++;
        }
        if (!in[i]->clip) {
            out[n].x = in[i]->sx;
            out[n].y = in[i]->sy;
            out[n].ooz = in[i]->ooz;
            if (in[i]->vtype) {
                COPY_COLOR(out[n].color, colors[i][0]);
            } else {
                COPY_COLOR(out[n].color, _nj_light_material_.diffuse);
            }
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
