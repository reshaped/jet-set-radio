#ifndef NJCNKSIMPLEBUF_H
#define NJCNKSIMPLEBUF_H

#include <ninja.h>

/* a vertex as the simple vertex routines leave it, 32 bytes, which the simple
 * strips index. z is its depth in view space. x, y and ooz are its screen
 * position and 1 / z. a D8 strip reads the words at inten and spec as packed
 * ARGB colors, not Floats */
typedef struct {
    Float z, x, y, ooz;
    Float inten, spec, nx, ny;
} NJS_CNK_SIMPLE_BUF;

void njCnkSimplePlist(Sint16 *plist, Int clipnum, NJS_CNK_SIMPLE_BUF *vbuf);

extern Float _nj_uv_scroll_u_;
extern Float _nj_uv_scroll_v_;

#endif
