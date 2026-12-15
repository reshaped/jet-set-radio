#include <kamui.h>
#include "ninja/njcnkmodel.h"

/* the fields of an NJD_CO_P3 chunk's count. it holds the triangle count, and
 * the Sint16s to skip after each triangle's indices */
#define TRIANGLE_BITS 0x3fff
#define SKIP_SHIFT 14
#define SKIP_BITS 3

/* send the triangles of list as a modifier volume at sq, and return the
 * address after the last. count & TRIANGLE_BITS must not be 0. the first
 * triangle goes out before the count is tested. with a count of 0, the loop
 * then runs until the count wraps around. only the port's caller skips a chunk
 * of none.
 *
 * a triangle takes two 32-byte packets: the command, then x, y and ooz of a, b
 * and c. c's y and ooz fall in the second packet. with two triangles or more,
 * njEndModifier's header goes before the last */
Uint32 *njCnkModPolygon(Sint16 *list, ModifierVertex *vertices, Uint32 count,
                        Uint32 *sq)
{
    register Float *a, *b, *c;
    register Float x, y, ooz;
    register Uint32 extra;

    prefetch(list + 3);
    extra = (count >> SKIP_SHIFT) & SKIP_BITS;
    count &= TRIANGLE_BITS;
    _nj_draw_polygon_ += count * 3;
    _nj_calc_polygon_ += count * 3;
    do {
        a = &vertices[*list++].x;
        prefetch(a);
        *sq = KM_VERTEXPARAM_ENDOFSTRIP;
        sq += 4;
        b = &vertices[*list++].x;
        c = &vertices[*list++].x;
        prefetch(b);
        x = *a++;
        y = *a++;
        ooz = *a;
        *(Float *)--sq = ooz;
        *(Float *)--sq = y;
        *(Float *)--sq = x;
        sq += 6;
        prefetch(c);
        x = *b++;
        y = *b++;
        ooz = *b;
        *(Float *)--sq = ooz;
        *(Float *)--sq = y;
        *(Float *)--sq = x;
        x = *c++;
        sq += 4;
        *(Float *)--sq = x;
        prefetch(sq);
        y = *c++;
        sq += 3;
        ooz = *c;
        *(Float *)--sq = ooz;
        *(Float *)--sq = y;
        prefetch(sq);
        sq += 8;
        list += extra;
        if (count == 2) {
            sq = njEndModifier(sq);
        }
        prefetch(list + 3);
    } while (--count);
    return sq;
}
