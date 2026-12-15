#include "ninja/njcnksimpled8.h"

/* send the strips as a SimplePolygon routine does, or with TEXTURED as a
 * SimpleTexture one does. a strip's vertex count is followed by the indices of
 * its first two vertices, and each later index completes a triangle */
Uint32 *DRAW_STRIP(Sint16 *list, NJS_CNK_SIMPLE_BUF *vertices, Uint32 strips,
                   Uint32 *sq
#if defined(NONMATCHING) && defined(TEXTURED)
                   ,
                   Float uv_scale
#endif
)
{
#if defined(NONMATCHING) && defined(TEXTURED)
    /* the table calls this routine as a SimpleTexture, with uv_scale. only
     * the port declares it, and nothing reads it */
    (void)uv_scale;
#endif
    register NJS_CNK_SIMPLE_BUF *a, *b, *c;
    register Float *pos;
    register Float x, y, ooz, color;
#ifdef ENVIRONMENT
    register Float spec, u, v, us, vs;
#endif
    register Int n, user;
    register Int drawn, tested;
    register Int emitted;
#ifdef NEAR_CLIP
    register Int clip;
#endif
#ifndef DOUBLE_SIDED
    register Float winding, mirror, area;
#endif

    prefetch(list + 3);
    user = (strips >> 14) & 3;
    strips &= 0x3fff;
#ifdef ENVIRONMENT
    if (_nj_control_3d_flag_ & NJD_CONTROL_3D_ENV_UV_SCROLL) {
        us = _nj_uv_scroll_u_ + 0.5F;
        vs = _nj_uv_scroll_v_ + 0.5F;
    } else {
        vs = us = 0.5F;
    }
#endif
    tested = drawn = 0;
#ifndef DOUBLE_SIDED
    mirror = 1.0F;
    if (_nj_control_3d_flag_ & NJD_CONTROL_3D_MIRROR_MODEL) {
        mirror = -1.0F;
    }
#endif
    do {
        n = *list++;
        a = &vertices[*list++];
        prefetch(a);
#ifndef DOUBLE_SIDED
        winding = mirror;
#endif
        if (n < 0) {
            n = -n;
#ifndef DOUBLE_SIDED
            winding = -winding;
#endif
        }
#ifdef TEXTURED
        /* a textured strip follows each index with a UV pair. the routine skips
         * it: environment mapping makes u and v from the normal */
        list += 2;
#endif
        tested += n;
        n -= 2;
        emitted = 0;
        b = &vertices[*list++];
        prefetch(b);
#ifdef TEXTURED
        list += 2;
#endif
        do {
            c = &vertices[*list++];
#if defined(ENVIRONMENT) && !defined(NEAR_CLIP)
            /* the environment routine without NEAR_CLIP prefetches b here,
             * where the others prefetch c. a vertex is then first prefetched in
             * the triangle that sends it as b */
            prefetch(b);
#else
            prefetch(c);
#endif
#ifdef TEXTURED
            list += 2;
#endif
#ifdef NEAR_CLIP
            clip = 0;
            if (a->z <= 1.0F || b->z <= 1.0F || c->z <= 1.0F) {
                clip = 1;
#ifndef DOUBLE_SIDED
                area = 1.0F;
            } else {
                area = ((b->x - a->x) * (c->y - b->y) -
                        (b->y - a->y) * (c->x - b->x)) *
                       winding;
#endif
            }
#else
            area = ((b->x - a->x) * (c->y - b->y) -
                    (b->y - a->y) * (c->x - b->x)) *
                   winding;
#endif
#ifdef DOUBLE_SIDED
            if (!clip) {
#else
            if (area < 0.0F) {
#endif
                if (!emitted) {
                    EMIT(a, KM_VERTEXPARAM_NORMAL)
                }
                EMIT(b, KM_VERTEXPARAM_NORMAL)
            } else if (emitted) {
                EMIT(b, KM_VERTEXPARAM_ENDOFSTRIP)
                drawn += emitted;
                emitted = 0;
            }
#ifdef NEAR_CLIP
            if (clip) {
                if (a->z > 1.0F || b->z > 1.0F || c->z > 1.0F) {
#ifdef DOUBLE_SIDED
                    sq = NEAR_CLIP(a, b, c, sq);
#else
                    sq = NEAR_CLIP(a, b, c, sq, winding);
#endif
                }
            }
#endif
            list += user;
            prefetch(list + 3);
#ifndef DOUBLE_SIDED
            winding = -winding;
#endif
            a = b;
            b = c;
        } while (--n);
        if (emitted) {
            EMIT(c, KM_VERTEXPARAM_ENDOFSTRIP)
            drawn += emitted;
        }
    } while (--strips);
    _nj_draw_polygon_ += drawn;
    _nj_calc_polygon_ += tested;
    return sq;
}
