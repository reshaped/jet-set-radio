#include "ninja/njcnkpolyclip.h"

/* send the part of triangle a, b, c beyond z = 1 through the store queue at sq,
 * as one strip. it returns the queue address after the strip. a, b and c must
 * not all have clip set. a single-sided routine sends nothing for a back face,
 * which it tells by view space and winding. packed and lighting are a D8
 * strip's colors and lighting flag */
Uint32 *POLYGON_NEAR(NJS_CNK_VERTEX_BUF *a, NJS_CNK_VERTEX_BUF *b,
                     NJS_CNK_VERTEX_BUF *c, Uint32 *sq, Float winding
#ifdef PACKED_COLORS
                     ,
                     Uint32 *packed, Int lighting
#endif
)
{
    ClipVertex out[4];
    NJS_CNK_VERTEX_BUF *in[3];
    /* njCalculateChunkLights writes a lit vertex i's diffuse and offset colors
     * to colors[i]. the cut polygon takes only the diffuse */
    NJS_ARGB colors[3][2];
    register Float scale_x, scale_y, cx, cy;
    register Float x, y, t;
    register Int n, i, j;

#ifdef DOUBLE_SIDED
    register Int reverse;
#define REVERSE_NORMAL reverse
#else
#define REVERSE_NORMAL 0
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

#ifdef DOUBLE_SIDED
    reverse = 0;
    if ((c->p.x * (b->p.z * a->p.y - b->p.y * a->p.z) +
         c->p.y * (b->p.x * a->p.z - b->p.z * a->p.x) +
         c->p.z * (b->p.y * a->p.x - b->p.x * a->p.y)) *
            winding >=
        0.0F) {
        reverse = 1;
    }
#endif
#ifdef PACKED_COLORS
    if (!lighting) {
        UNPACK(colors[0], packed[0]);
        UNPACK(colors[1], packed[1]);
        UNPACK(colors[2], packed[2]);
    } else {
        njCalculateChunkLights(colors[0], &a->p, &a->v, REVERSE_NORMAL);
        njRgbAdd1(packed[0], colors[0]);
        njCalculateChunkLights(colors[1], &b->p, &b->v, REVERSE_NORMAL);
        njRgbAdd1(packed[1], colors[1]);
        njCalculateChunkLights(colors[2], &c->p, &c->v, REVERSE_NORMAL);
        njRgbAdd1(packed[2], colors[2]);
    }
#elif defined(VERTEX_NORMALS)
    njCalculateChunkLights(colors[0], &a->p, &a->v, REVERSE_NORMAL);
    njCalculateChunkLights(colors[1], &b->p, &b->v, REVERSE_NORMAL);
    njCalculateChunkLights(colors[2], &c->p, &c->v, REVERSE_NORMAL);
    if (a->vtype) {
        njRgbAdd1(a->col.argb[0], colors[0]);
        njRgbAdd1(b->col.argb[0], colors[1]);
        njRgbAdd1(c->col.argb[0], colors[2]);
    }
#else
    if (a->vtype == VTYPE_NO_COLOR) {
        njCalculateChunkLights(colors[0], &a->p, &a->v, REVERSE_NORMAL);
        njCalculateChunkLights(colors[1], &b->p, &b->v, REVERSE_NORMAL);
        njCalculateChunkLights(colors[2], &c->p, &c->v, REVERSE_NORMAL);
    } else if (a->vtype == VTYPE_COLOR) {
        UNPACK(colors[0], a->col.argb[0]);
        UNPACK(colors[1], b->col.argb[0]);
        UNPACK(colors[2], c->col.argb[0]);
    } else {
        njCalculateChunkLights(colors[0], &a->p, &a->v, REVERSE_NORMAL);
        njRgbAdd1(a->col.argb[0], colors[0]);
        njCalculateChunkLights(colors[1], &b->p, &b->v, REVERSE_NORMAL);
        njRgbAdd1(b->col.argb[0], colors[1]);
        njCalculateChunkLights(colors[2], &c->p, &c->v, REVERSE_NORMAL);
        njRgbAdd1(c->col.argb[0], colors[2]);
    }
#endif
    /* walk the edges c-a, a-b and b-c. an edge that crosses z = 1 adds the
     * projected point where it does. that point blends its ends' colors. a
     * vertex beyond z = 1 adds itself */
    n = 0;
    j = 2;
    for (i = 0; i < 3; i++) {
        if (in[j]->clip ^ in[i]->clip) {
            t = (1.0F - in[j]->p.z) / (in[i]->p.z - in[j]->p.z);
            x = in[j]->p.x + (in[i]->p.x - in[j]->p.x) * t;
            y = in[j]->p.y + (in[i]->p.y - in[j]->p.y) * t;
            out[n].x = x * scale_x + cx;
            out[n].y = y * scale_y + cy;
            out[n].ooz = 1.0F;
            BLEND_COLOR(out[n].color, colors[j][0], colors[i][0]);
            n++;
        }
        if (!in[i]->clip) {
            out[n].x = in[i]->sx;
            out[n].y = in[i]->sy;
            out[n].ooz = in[i]->ooz;
            COPY_COLOR(out[n].color, colors[i][0]);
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
