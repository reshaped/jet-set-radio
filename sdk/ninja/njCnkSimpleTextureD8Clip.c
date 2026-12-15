#include "ninja/njcnksimpletexd8db.h"

Uint32 *njCnkSimpleTextureD8NearClip(NJS_CNK_SIMPLE_BUF *, NJS_CNK_SIMPLE_BUF *,
                                     NJS_CNK_SIMPLE_BUF *, Uint32 *, Float,
                                     Float, Float, Float, Float, Float, Float);

Uint32 *njCnkSimpleTextureD8Clip(Sint16 *list, NJS_CNK_SIMPLE_BUF *vertices,
                                 Uint32 strips, Uint32 *sq, Float uv_scale)
{
    register NJS_CNK_SIMPLE_BUF *a, *b, *c;
    register Float *pos;
    register Float x, y, ooz, diffuse, specular;
    register Float u0, v0, u1, v1, u2, v2;
    register Int n, drawn, calculated, emitted, clip;
    register Uint32 user;
    register Float mirror, winding, area;

    prefetch(list + 3);
    /* strips' bits 14 and 15 count the Sint16s of user data after a triangle */
    user = (strips >> 14) & 3;
    strips &= 0x3fff;
    calculated = drawn = 0;
    mirror = 1.0F;
    if (_nj_control_3d_flag_ & NJD_CONTROL_3D_MIRROR_MODEL) {
        mirror = -1.0F;
    }
    do {
        n = *list++;
        a = &vertices[*list++];
        prefetch(a);
        winding = mirror;
        if (n < 0) {
            n = -n;
            winding = -winding;
        }
        calculated += n;
        n -= 2;
        emitted = 0;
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
            if (a->z <= 1.0F || b->z <= 1.0F || c->z <= 1.0F) {
                clip = 1;
                /* a positive area, as a back face has, ends the open strip */
                area = 1.0F;
            } else {
                area = ((b->x - a->x) * (c->y - b->y) -
                        (b->y - a->y) * (c->x - b->x)) *
                       winding;
            }
            if (area < 0.0F) {
                if (!emitted) {
                    D8_EMIT(a, KM_VERTEXPARAM_NORMAL, u0, v0);
                }
                D8_EMIT(b, KM_VERTEXPARAM_NORMAL, u1, v1);
            } else if (emitted) {
                D8_EMIT(b, KM_VERTEXPARAM_ENDOFSTRIP, u1, v1);
                drawn += emitted;
                emitted = 0;
            }
            if (clip) {
                if (a->z > 1.0F || b->z > 1.0F || c->z > 1.0F) {
                    sq = njCnkSimpleTextureD8NearClip(a, b, c, sq, u0, v0, u1,
                                                      v1, u2, v2, winding);
                }
            }
            list += user;
            prefetch(list + 3);
            winding = -winding;
            a = b;
            b = c;
            u0 = u1;
            v0 = v1;
            u1 = u2;
            v1 = v2;
        } while (--n);
        if (emitted) {
            D8_EMIT(c, KM_VERTEXPARAM_ENDOFSTRIP, u2, v2);
            drawn += emitted;
        }
    } while (--strips);
    _nj_draw_polygon_ += drawn;
    _nj_calc_polygon_ += calculated;
    return sq;
}
