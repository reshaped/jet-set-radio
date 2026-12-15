#ifndef NJCNKSHAPE_H
#define NJCNKSHAPE_H

#include "ninja/njcnkmotion.h"

/* a vertex chunk's two words, its type and its count, come before its
 * vertices */
#define CHUNK_HEADER_WORDS 2
/* the offset a layout gives a field it lacks */
#define NO_FIELD (-1)

extern Int _nj_cnk_shape_nextstep_;
extern Int _nj_cnk_shape_v_ini_;
extern Int _nj_cnk_shape_n_ini_;
extern Int _nj_cnk_shape_c_ini_;

Float njCnkGetSplineKFdata(NJS_MKEY_P *keys, Uint32 index, Uint32 nb,
                           void **out);
Float njCnkGetLinearKFdata(NJS_MKEY_P *keys, Uint32 index, Uint32 nb,
                           void **out);
void njCnkInterpolatesF3(NJS_POINT3 *p1, NJS_POINT3 *p2, NJS_POINT3 *out,
                         Float rate);
void njCnkInterpolatesNormal(NJS_VECTOR *v1, NJS_VECTOR *v2, Float *out,
                             Float rate);
void njCnkInterpolatesSF3(NJS_POINT3 *p0, NJS_POINT3 *p1, NJS_POINT3 *p2,
                          NJS_POINT3 *p3, Float t, NJS_POINT3 *out);

#endif
