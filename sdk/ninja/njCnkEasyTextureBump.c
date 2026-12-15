#include "ninja/njcnkeasybump.h"

/* send the strips of list as njCnkEasyTexture does, for a bump texture.
 * every vertex goes out with the two packed colors BUMP_LIGHTING sets, in
 * place of its intensity */
Uint32 *njCnkEasyTextureBump(Sint16 *list, EasyVertex *vertices, Uint32 count,
                             Uint32 *sq, Float uv_scale)
{
    Uint32 specular, diffuse;
    register Int n, drawn, tested;
    register Uint32 extra;
    register Float *p;
    register Float x, y, ooz, u, v;

    BUMP_LIGHTING();
    prefetch(list + 3);
    extra = (count >> 14) & 3;
    count &= 0x3fff;
    drawn = 0;
    tested = 0;

    do {
        n = *list++;
        p = &vertices[*list++].x;
        prefetch(p);
        if (n < 0) {
            n = -n;
        }
        u = *list++ * uv_scale;
        v = *list++ * uv_scale;
        prefetch(list + 3);
        x = *p++;
        tested += n;
        y = *p++;
        drawn += n;
        ooz = *p;
        n -= 2;

        p = &vertices[*list++].x;
        prefetch(p);
        BUMP_VERTEX(u, v, KM_VERTEXPARAM_NORMAL);
        u = *list++ * uv_scale;
        v = *list++ * uv_scale;
        prefetch(list + 3);
        x = *p++;
        y = *p++;
        ooz = *p;

        do {
            p = &vertices[*list++].x;
            prefetch(p);
            BUMP_VERTEX(u, v, KM_VERTEXPARAM_NORMAL);
            u = *list++ * uv_scale;
            v = *list++ * uv_scale;
            list += extra;
            prefetch(list + 3);
            x = *p++;
            y = *p++;
            ooz = *p;
        } while (--n);

        BUMP_VERTEX(u, v, KM_VERTEXPARAM_ENDOFSTRIP);
    } while (--count);
    _nj_draw_polygon_ += drawn;
    _nj_calc_polygon_ += tested;
    return sq;
}
