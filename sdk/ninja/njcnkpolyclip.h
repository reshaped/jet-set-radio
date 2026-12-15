/* the parts that the untextured near clips share. a ClipVertex is a corner of
 * the clipped polygon. x, y and ooz are its screen position and 1 / z. EMIT
 * packs color into packed as it sends the corner. BLEND_COLOR blends by the
 * caller's t */
#include <kamui.h>
#include <machine.h>
#include <sg_xpt.h>

#include "ninja/njcnkbuf.h"

typedef struct {
    NJS_ARGB color;
    Uint32 packed;
    Float ooz, y, x;
} ClipVertex;

/* UNPACK spreads src, a packed ARGB word, into dst's four Floats, each from
 * 0 to 1 */
#define UNPACK(dst, src)                                                       \
    ((Float *)(dst))[0] = (((src) >> 24) & 255) / 255.0F;                      \
    ((Float *)(dst))[1] = (((src) >> 16) & 255) / 255.0F;                      \
    ((Float *)(dst))[2] = (((src) >> 8) & 255) / 255.0F;                       \
    ((Float *)(dst))[3] = ((src) & 255) / 255.0F

#define COPY_COLOR(dst, src)                                                   \
    (dst).a = (src).a;                                                         \
    (dst).r = (src).r;                                                         \
    (dst).g = (src).g;                                                         \
    (dst).b = (src).b

#define BLEND_COLOR(dst, start, end)                                           \
    (dst).a = t * ((end).a - (start).a) + (start).a;                           \
    (dst).r = t * ((end).r - (start).r) + (start).r;                           \
    (dst).g = t * ((end).g - (start).g) + (start).g;                           \
    (dst).b = t * ((end).b - (start).b) + (start).b

#define EMIT(v, cmd)                                                           \
    (v).packed = njRgbPack(&(v).color);                                        \
    sq += 7;                                                                   \
    *--sq = (v).packed;                                                        \
    sq -= 2;                                                                   \
    *(Float *)--sq = (v).ooz;                                                  \
    *(Float *)--sq = (v).y;                                                    \
    *(Float *)--sq = (v).x;                                                    \
    *--sq = (cmd);                                                             \
    prefetch(sq);                                                              \
    sq += 8
