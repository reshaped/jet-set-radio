#include "ninja/njcnksimpletexd8db.h"

/* load the vertex at pos from x on, past its view depth. u and v are its nx
 * and ny, halved, plus the offsets */
#define LOAD_ENV_VERTEX()                                                      \
    {                                                                          \
        pos++;                                                                 \
        x = *pos++;                                                            \
        y = *pos++;                                                            \
        ooz = *pos++;                                                          \
        diffuse = *pos++;                                                      \
        specular = *pos++;                                                     \
        u = *pos++ * 0.5F + offset_u;                                          \
        v = *pos * 0.5F + offset_v;                                            \
    }

/* send double-sided D8 environment strips whole, with UVs from each vertex's
 * nx and ny. the port calls it through a SimpleTexture pointer and so passes
 * it a uv_scale, which goes unread */
Uint32 *njCnkSimpleTextureD8EnvDb(Sint16 *list, NJS_CNK_SIMPLE_BUF *vertices,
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
    register Float *pos;
    register Float x, y, ooz, u, v, diffuse, specular;
    register Int n, drawn, calculated, user;
    register Float offset_u, offset_v;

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
    drawn = 0;
    calculated = 0;
    do {
        n = *list++;
        pos = (Float *)&vertices[*list++];
        prefetch(pos);
        /* nx and ny give the UVs, so each index's two UV words go unread */
        list += 2;
        if (n < 0) {
            n = -n;
        }
        prefetch(list + 3);
        calculated += n;
        drawn += n;
        n -= 2;

        /* each vertex is sent after the next one's prefetch, so the next's
         * line arrives while the send runs */
        LOAD_ENV_VERTEX();
        pos = (Float *)&vertices[*list++];
        prefetch(pos);
        D8_WRITE_VERTEX(KM_VERTEXPARAM_NORMAL, u, v);
        list += 2;
        prefetch(list + 3);
        LOAD_ENV_VERTEX();

        do {
            pos = (Float *)&vertices[*list++];
            prefetch(pos);
            D8_WRITE_VERTEX(KM_VERTEXPARAM_NORMAL, u, v);
            list += 2;
            list += user;
            prefetch(list + 3);
            LOAD_ENV_VERTEX();
        } while (--n);
        D8_WRITE_VERTEX(KM_VERTEXPARAM_ENDOFSTRIP, u, v);
    } while (--strips);
    _nj_draw_polygon_ += drawn;
    _nj_calc_polygon_ += calculated;
    return sq;
}
