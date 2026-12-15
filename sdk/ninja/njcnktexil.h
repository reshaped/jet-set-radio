#include "ninja/njcnktex.h"

#ifdef CNK_NEAR_CLIP
Uint32 *CNK_NEAR_CLIP(NJS_CNK_VERTEX_BUF *a, NJS_CNK_VERTEX_BUF *b,
                      NJS_CNK_VERTEX_BUF *c, Uint32 *sq
#ifndef CNK_ENV
                      ,
                      Float u0, Float t0, Float u1, Float t1, Float u2, Float t2
#endif
#ifndef CNK_DB
                      ,
                      Float winding
#endif
);
#endif

/* send the strips as a StripUV routine does, unlit. each index is followed by
 * its UV pair, and in a VN strip by its normal. scale scales the pairs, which
 * an environment-mapped routine skips. a vertex whose vtype is set goes out in
 * its own colors. any other goes out in _nj_light_material_'s diffuse and
 * specular. a double-sided routine draws back faces too */
Uint32 *CNK_TEXTURE(Sint16 *p, NJS_CNK_VERTEX_BUF *vb, Uint32 strips,
                    Uint32 *sq, Float scale)
{
    NJS_ARGB diffuse_color, specular_color;
#ifdef CNK_VN
    NJS_VECTOR strip_normal;
#endif
    register Uint32 diffuse, specular;
    register NJS_CNK_VERTEX_BUF *v0, *v1, *v2;
#ifndef CNK_ENV
    register Float u0, t0, u1, t1, u2, t2;
#endif
#ifndef CNK_DB
    register Float winding, side;
#endif
    register Int n, emitted, calc, draw;
    register Uint32 user;
#ifdef CNK_NEAR_CLIP
    register Int clip;
#endif

    diffuse = njRgbPack(&_nj_light_material_.diffuse);
    specular = njRgbPack(&_nj_light_material_.specular);
    prefetch(p + 3);
    user = (strips >> 14) & 3;
    strips &= 0x3fff;
    draw = 0;
    calc = 0;
    do {
        n = *p++;
        v0 = &vb[*p++];
        prefetch(v0);
#ifndef CNK_DB
        winding = 1.0F;
#endif
        if (n < 0) {
            n = -n;
#ifndef CNK_DB
            winding = -1.0F;
#endif
        }
        calc += n;
        n -= 2;
        emitted = 0;
        READ_UV(u0, t0);
        READ_NORMAL(v0);
        v1 = &vb[*p++];
        prefetch(v1);
        READ_UV(u1, t1);
        READ_NORMAL(v1);
        do {
            v2 = &vb[*p++];
            prefetch(v2);
            READ_UV(u2, t2);
            /* each VN routine transforms v2's normal once, in one of three
             * places. nothing between them reads the normal. so the place
             * changes the order of the code, not its result */
#if defined(CNK_DB) && (!defined(CNK_ENV) || !defined(CNK_NEAR_CLIP))
            READ_NORMAL(v2);
#endif
#ifdef CNK_NEAR_CLIP
            /* a vertex nearer than z = 1 has its clip set. a triangle with one
             * ends the open run as a back face does, and goes to CNK_NEAR_CLIP
             * below */
            clip = 0;
#ifdef CNK_ENV
            READ_NORMAL(v2);
#endif
            if (v0->clip || v1->clip || v2->clip) {
                clip = 1;
#ifndef CNK_DB
                side = 1.0F;
#endif
            }
#endif
#ifndef CNK_DB
#ifdef CNK_NEAR_CLIP
            else
#endif
            {
                side = ((v1->sx - v0->sx) * (v2->sy - v1->sy) -
                        (v1->sy - v0->sy) * (v2->sx - v1->sx)) *
                       winding;
            }
#if !defined(CNK_ENV) || !defined(CNK_NEAR_CLIP)
            READ_NORMAL(v2);
#endif
            if (side < 0.0F)
#elif defined(CNK_NEAR_CLIP)
            if (!clip)
#endif
            {
                if (!emitted) {
                    EMIT_VERTEX(0, v0, u0, t0, KM_VERTEXPARAM_NORMAL);
                }
                EMIT_VERTEX(1, v1, u1, t1, KM_VERTEXPARAM_NORMAL);
            }
#if !defined(CNK_DB) || defined(CNK_NEAR_CLIP)
            else if (emitted) {
                WRITE_VERTEX(1, v1, u1, t1, KM_VERTEXPARAM_ENDOFSTRIP);
                draw += emitted + 1;
                emitted = 0;
            }
#endif
#ifdef CNK_NEAR_CLIP
            /* CNK_NEAR_CLIP draws a triangle with some but not all of its
             * vertices nearer than z = 1. one with all three nearer has
             * nothing to draw */
            if (clip && !(v0->clip & v1->clip & v2->clip)) {
                sq = CNK_NEAR_CLIP(v0, v1, v2, sq
#ifndef CNK_ENV
                                   ,
                                   u0, t0, u1, t1, u2, t2
#endif
#ifndef CNK_DB
                                   ,
                                   winding
#endif
                );
            }
#endif
            p += user;
            prefetch(p + 3);
#ifndef CNK_DB
            winding = -winding;
#endif
            v0 = v1;
            v1 = v2;
#ifndef CNK_ENV
            u0 = u1;
            t0 = t1;
            u1 = u2;
            t1 = t2;
#endif
        } while (--n);
        if (emitted) {
            WRITE_VERTEX(2, v2, u2, t2, KM_VERTEXPARAM_ENDOFSTRIP);
            draw += emitted + 1;
        }
    } while (--strips);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return sq;
}
