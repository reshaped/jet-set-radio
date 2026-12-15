#include "ninja/njcnkeasybump.h"

/* the colors BUMP_LIGHTING sets, at file scope so that
 * njCnkEasyTextureBumpNearClip sends them too */
static Uint32 specular, diffuse;

#define EMIT_BUMP(point, u, v, command)                                        \
    pos = &(point)->x;                                                         \
    x = *pos++;                                                                \
    y = *pos++;                                                                \
    ooz = *pos;                                                                \
    BUMP_VERTEX(u, v, command)

Uint32 *njCnkEasyTextureBumpNearClip(EasyVertex *, EasyVertex *, EasyVertex *,
                                     Uint32 *, Float, Float, Float, Float,
                                     Float, Float);

/* send the strips of list as njCnkEasyTextureBump does, clipped at the near
 * plane z = 1. a triangle joins the open strip only if every vertex has ooz
 * above 0 and below 1. unlike in njCnkEasyPolygonClip, a vertex at ooz 1 keeps
 * it out. any other triangle ends the strip, and njCnkEasyTextureBumpNearClip
 * draws it if a vertex has ooz in that range. _nj_draw_polygon_ gets the
 * vertices sent */
Uint32 *njCnkEasyTextureBumpClip(Sint16 *list, EasyVertex *vertices,
                                 Uint32 count, Uint32 *sq, Float uv_scale)
{
    register EasyVertex *a, *b, *c;
    register Float *pos;
    register Float x, y, ooz, u0, v0, u1, v1, u2, v2;
    register Int n, run, drawn, tested, clip;
    register Uint32 extra;

    BUMP_LIGHTING();
    prefetch(list + 3);
    extra = (count >> 14) & 3;
    count &= 0x3fff;
    tested = drawn = 0;
    do {
        n = *list++;
        a = &vertices[*list++];
        prefetch(a);
        if (n < 0) {
            n = -n;
        }
        tested += n;
        n -= 2;
        run = 0;
        u0 = *list++ * uv_scale;
        v0 = *list++ * uv_scale;
        b = &vertices[*list++];
        prefetch(b);
        u1 = *list++ * uv_scale;
        v1 = *list++ * uv_scale;
        do {
            c = &vertices[*list++];
            prefetch(c);
            u2 = *list++ * uv_scale;
            v2 = *list++ * uv_scale;

            clip = 0;
            if (!(a->ooz > 0.0F && b->ooz > 0.0F && c->ooz > 0.0F &&
                  a->ooz < 1.0F && b->ooz < 1.0F && c->ooz < 1.0F)) {
                clip = 1;
            }
            if (!clip) {
                if (!run) {
                    EMIT_BUMP(a, u0, v0, KM_VERTEXPARAM_NORMAL);
                    run++;
                }
                EMIT_BUMP(b, u1, v1, KM_VERTEXPARAM_NORMAL);
                run++;
            } else if (run) {
                EMIT_BUMP(b, u1, v1, KM_VERTEXPARAM_ENDOFSTRIP);
                run++;
                drawn += run;
                run = 0;
            }
            if (clip) {
                if ((a->ooz > 0.0F && a->ooz < 1.0F) ||
                    (b->ooz > 0.0F && b->ooz < 1.0F) ||
                    (c->ooz > 0.0F && c->ooz < 1.0F)) {
                    sq = njCnkEasyTextureBumpNearClip(a, b, c, sq, u0, v0, u1,
                                                      v1, u2, v2);
                }
            }
            list += extra;
            prefetch(list + 3);
            a = b;
            b = c;
            u0 = u1;
            v0 = v1;
            u1 = u2;
            v1 = v2;
        } while (--n);
        if (run) {
            EMIT_BUMP(c, u2, v2, KM_VERTEXPARAM_ENDOFSTRIP);
            run++;
            drawn += run;
        }
    } while (--count);
    _nj_draw_polygon_ += drawn;
    _nj_calc_polygon_ += tested;
    return sq;
}

/* njCnkEasyTextureClip.c's ClipPoint, whose six-word copy the clip loop
 * repeats. unused stands where that one keeps intensity, and EMIT sends from
 * v on */
typedef struct {
    Float unused;
    Float v, u;
    Float ooz, sy, sx;
    Float x, y, z;
} ClipPoint;

#define DECODE(dst, src, s, t)                                                 \
    (dst).z = 1.0F / (src)->ooz;                                               \
    (dst).u = s;                                                               \
    (dst).v = t;                                                               \
    (dst).sx = (src)->x;                                                       \
    (dst).sy = (src)->y;                                                       \
    (dst).ooz = (src)->ooz;                                                    \
    (dst).x = ((src)->x - cx) * (dst).z * ix;                                  \
    (dst).y = ((src)->y - cy) * (dst).z * iy

#define EMIT(point, command)                                                   \
    src = &(point).v;                                                          \
    sq += 8;                                                                   \
    *--sq = specular;                                                          \
    *--sq = diffuse;                                                           \
    *(Float *)--sq = *src++;                                                   \
    *(Float *)--sq = *src++;                                                   \
    *(Float *)--sq = *src++;                                                   \
    *(Float *)--sq = *src++;                                                   \
    *(Float *)--sq = *src;                                                     \
    *--sq = command;                                                           \
    prefetch(sq);                                                              \
    sq += 8

/* njCnkEasyTextureNearClip's clip, for a triangle of a bump texture. every
 * point goes out with BUMP_LIGHTING's colors */
Uint32 *njCnkEasyTextureBumpNearClip(EasyVertex *a, EasyVertex *b,
                                     EasyVertex *c, Uint32 *sq, Float u0,
                                     Float v0, Float u1, Float v1, Float u2,
                                     Float v2)
{
    ClipPoint in[3];
    ClipPoint out[4];
    register Float scale_x, scale_y, cx, cy, ix, iy;
    register Float t, x, y;
    register Int i, j, n;
    register Float *src, *dst;

    if (_nj_control_3d_flag_ & NJD_CONTROL_3D_DISABLE_NEAR_CLIP) {
        return sq;
    }
    scale_x = _nj_screen_.dist * _nj_scr_aspect_x_;
    scale_y = _nj_screen_.dist * _nj_scr_aspect_y_;
    ix = 1.0F / scale_x;
    cx = _nj_screen_.cx;
    cy = _nj_screen_.cy;
    iy = 1.0F / scale_y;
    DECODE(in[0], a, u0, v0);
    DECODE(in[1], b, u1, v1);
    DECODE(in[2], c, u2, v2);

    /* out gets the part beyond z = 1. it takes the edges c to a, a to b and b
     * to c in turn. it holds each vertex beyond the plane and each point where
     * an edge crosses it. one vertex beyond gives three points, and two give
     * four */
    n = 0;
    j = 2;
    for (i = 0; i < 3; i++) {
        if ((in[j].z <= 1.0F) ^ (in[i].z <= 1.0F)) {
            t = (1.0F - in[j].z) / (in[i].z - in[j].z);
            x = (in[j].x + t * (in[i].x - in[j].x)) * scale_x + cx;
            y = (in[j].y + t * (in[i].y - in[j].y)) * scale_y + cy;
            dst = &out[n].x;
            *--dst = x;
            *--dst = y;
            *--dst = 1.0F;
            *--dst = in[j].u + (in[i].u - in[j].u) * t;
            *--dst = in[j].v + (in[i].v - in[j].v) * t;
            n++;
        }
        if (in[i].z > 1.0F) {
            dst = &out[n].x;
            src = &in[i].x;
            *--dst = *--src;
            *--dst = *--src;
            *--dst = *--src;
            *--dst = *--src;
            *--dst = *--src;
            *--dst = *--src;
            n++;
        }
        j = i;
    }

    /* out's points run around the polygon. a strip takes a quad's in the order
     * 0, 1, 3, 2 */
    EMIT(out[0], KM_VERTEXPARAM_NORMAL);
    EMIT(out[1], KM_VERTEXPARAM_NORMAL);
    if (n != 3) {
        EMIT(out[3], KM_VERTEXPARAM_NORMAL);
    }
    EMIT(out[2], KM_VERTEXPARAM_ENDOFSTRIP);
    _nj_draw_polygon_ += n;
    return sq;
}
