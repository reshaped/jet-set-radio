#include "ninja/njcnksimpled8.h"

/* DRAW_STRIP for a double-sided strip without near clipping. it takes and
 * returns what njcnksimpled8strip.h's DRAW_STRIP does. with no facing test,
 * every vertex of every strip goes out. each vertex is prefetched while the one
 * before it goes out. pos starts at a vertex's z, its first word, for the
 * prefetch, and steps past it to x */
Uint32 *DRAW_STRIP(Sint16 *list, NJS_CNK_SIMPLE_BUF *vertices, Uint32 strips,
                   Uint32 *sq)
{
    register Float *pos;
    register Float x, y, ooz, color;
#ifdef ENVIRONMENT
    register Float spec, u, v, us, vs;
#endif
    register Int n, user;
    register Int drawn, tested;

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
    drawn = 0;
    tested = 0;
    do {
        n = *list++;
        pos = &vertices[*list++].z;
        prefetch(pos);
        if (n < 0) {
            n = -n;
        }
        prefetch(list + 3);
        tested += n;
        drawn += n;
        n -= 2;

        pos++;
        LOAD_COMPONENTS()
        pos = &vertices[*list++].z;
        prefetch(pos);
        STORE_VERTEX(KM_VERTEXPARAM_NORMAL)
        prefetch(list + 3);
        pos++;
        LOAD_COMPONENTS()
        do {
            pos = &vertices[*list++].z;
            prefetch(pos);
            STORE_VERTEX(KM_VERTEXPARAM_NORMAL)
            list += user;
            prefetch(list + 3);
            pos++;
            LOAD_COMPONENTS()
        } while (--n);
        STORE_VERTEX(KM_VERTEXPARAM_ENDOFSTRIP)
    } while (--strips);
    _nj_draw_polygon_ += drawn;
    _nj_calc_polygon_ += tested;
    return sq;
}
