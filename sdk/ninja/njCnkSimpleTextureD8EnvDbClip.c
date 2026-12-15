#include "ninja/njcnksimpletexd8db.h"

/* njCnkSimpleTextureD8EnvDb with a near plane at z = 1, whose triangles
 * njCnkSimpleTextureD8EnvDbNearClip clips. the port calls it through a
 * SimpleTexture pointer and so passes it a uv_scale, which goes unread */
Uint32 *njCnkSimpleTextureD8EnvDbClip(Sint16 *list,
                                      NJS_CNK_SIMPLE_BUF *vertices,
                                      Uint32 strips, Uint32 *sq
#ifdef NONMATCHING
                                      ,
                                      Float uv_scale
#endif
)
{
#ifdef NONMATCHING
    (void)uv_scale;
#endif
    register NJS_CNK_SIMPLE_BUF *a, *b, *c;
    register Float *pos;
    register Float x, y, ooz, diffuse, specular;
    register Float u, v, offset_u, offset_v;
    register Int n, drawn, calculated, emitted, clip;
    register Uint32 user;

    prefetch(list + 3);
    /* strips' bits 14 and 15 count the Sint16s of user data after a triangle */
    user = (strips >> 14) & 3;
    strips &= 0x3fff;
    if (_nj_control_3d_flag_ & NJD_CONTROL_3D_ENV_UV_SCROLL) {
        offset_u = _nj_uv_scroll_u_ + 0.5F;
        offset_v = _nj_uv_scroll_v_ + 0.5F;
    } else {
        offset_v = offset_u = 0.5F;
    }
    calculated = drawn = 0;
    do {
        n = *list++;
        a = &vertices[*list++];
        prefetch(a);
        if (n < 0) {
            n = -n;
        }
        calculated += n;
        n -= 2;
        emitted = 0;
        list += 2;
        b = &vertices[*list++];
        prefetch(b);
        list += 2;
        do {
            c = &vertices[*list++];
            prefetch(c);
            list += 2;

            clip = 0;
            if (a->z <= 1.0F || b->z <= 1.0F || c->z <= 1.0F) {
                clip = 1;
            }
            /* both sides show, so only a triangle with a z of 1 or less ends
             * the open strip */
            if (!clip) {
                if (!emitted) {
                    D8_EMIT_ENV(a, KM_VERTEXPARAM_NORMAL);
                }
                D8_EMIT_ENV(b, KM_VERTEXPARAM_NORMAL);
            } else if (emitted) {
                D8_EMIT_ENV(b, KM_VERTEXPARAM_ENDOFSTRIP);
                drawn += emitted;
                emitted = 0;
            }
            if (clip) {
                if (a->z > 1.0F || b->z > 1.0F || c->z > 1.0F) {
                    sq = njCnkSimpleTextureD8EnvDbNearClip(a, b, c, sq);
                }
            }
            list += user;
            prefetch(list + 3);
            a = b;
            b = c;
        } while (--n);
        if (emitted) {
            D8_EMIT_ENV(c, KM_VERTEXPARAM_ENDOFSTRIP);
            drawn += emitted;
        }
    } while (--strips);
    _nj_draw_polygon_ += drawn;
    _nj_calc_polygon_ += calculated;
    return sq;
}
