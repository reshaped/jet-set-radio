#include "ninja/njcnksimpletexd8db.h"

/* load the vertex at pos from x on, past its view depth. diffuse and specular
 * take its two color words */
#define LOAD_VERTEX()                                                          \
    {                                                                          \
        pos++;                                                                 \
        x = *pos++;                                                            \
        y = *pos++;                                                            \
        ooz = *pos++;                                                          \
        diffuse = *pos++;                                                      \
        specular = *pos;                                                       \
    }

/* send double-sided D8 strips whole: no triangle is culled, and their packed
 * colors pass unchanged */
Uint32 *njCnkSimpleTextureD8Db(Sint16 *list, NJS_CNK_SIMPLE_BUF *vertices,
                               Uint32 strips, Uint32 *sq, Float uv_scale)
{
    register Float *pos;
    register Float x, y, ooz, u, v, diffuse, specular;
    register Int n, drawn, calculated, user;

    prefetch(list + 3);
    /* strips' bits 14 and 15 count the Sint16s of user data after a triangle */
    user = (strips >> 14) & 3;
    strips &= 0x3fff;
    drawn = 0;
    calculated = 0;
    do {
        n = *list++;
        pos = (Float *)&vertices[*list++];
        prefetch(pos);
        if (n < 0) {
            n = -n;
        }
        u = *list++ * uv_scale;
        v = *list++ * uv_scale;
        prefetch(list + 3);
        calculated += n;
        drawn += n;
        n -= 2;

        /* each vertex is sent after the next one's prefetch, so the next's
         * line arrives while the send runs */
        LOAD_VERTEX();
        pos = (Float *)&vertices[*list++];
        prefetch(pos);
        D8_WRITE_VERTEX(KM_VERTEXPARAM_NORMAL, u, v);
        u = *list++ * uv_scale;
        v = *list++ * uv_scale;
        prefetch(list + 3);
        LOAD_VERTEX();

        do {
            pos = (Float *)&vertices[*list++];
            prefetch(pos);
            D8_WRITE_VERTEX(KM_VERTEXPARAM_NORMAL, u, v);
            u = *list++ * uv_scale;
            v = *list++ * uv_scale;
            list += user;
            prefetch(list + 3);
            LOAD_VERTEX();
        } while (--n);
        D8_WRITE_VERTEX(KM_VERTEXPARAM_ENDOFSTRIP, u, v);
    } while (--strips);
    _nj_draw_polygon_ += drawn;
    _nj_calc_polygon_ += calculated;
    return sq;
}
