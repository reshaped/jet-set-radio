#ifndef NJCNKDISPATCH_H
#define NJCNKDISPATCH_H

#include "ninja/njcnkbuf.h"
#include "ninja/njcnkmodel.h"

typedef Int VertexTransform(ChunkVertexArgs *);
/* a strip routine sends strips through the store queue. it takes the strips,
 * the NJS_CNK_VERTEX_BUFs they index, the strip chunk's count word and the
 * queue address. it returns the queue address after the last vertex it sends.
 * the count word's low 14 bits count the strips, at least 1. its bits 14 and
 * 15 count the Sint16s of user data after each triangle's last vertex. a strip
 * starts with its vertex count, at least 3, negated to reverse its facing
 * tests. each run of triangles drawn in a row goes out as a strip of its own.
 * a routine adds the vertices it reads to _nj_calc_polygon_, and those it
 * sends to _nj_draw_polygon_. StripUV, StripD8 and StripUVD8 add the
 * arguments ChunkFunctions describes */
typedef Uint32 *Strip(Sint16 *, NJS_CNK_VERTEX_BUF *, Uint32, Uint32 *);
typedef Uint32 *StripUV(Sint16 *, NJS_CNK_VERTEX_BUF *, Uint32, Uint32 *,
                        Float);
typedef Uint32 *StripD8(Sint16 *, NJS_CNK_VERTEX_BUF *, Uint32, Uint32 *, Int);
typedef Uint32 *StripUVD8(Sint16 *, NJS_CNK_VERTEX_BUF *, Uint32, Uint32 *,
                          Float, Int);

/* a row of _njCnkFunction or _njCnkFunctionClip, which a strip chunk's flags
 * index. the row's first half serves strips without UVs, and its second half
 * strips with them. each half holds an njSetkmColorMode mode, then
 * a routine for each strip format. the formats are plain, with VN normals and
 * with D8 colors. a UV routine also takes the UV scale. a D8 routine takes a
 * flag, 1 where the strip is lit */
typedef struct {
    Uint32 color;
    Strip *plain;
    Strip *normal;
    StripD8 *colored;
    Uint32 uv_color;
    StripUV *uv;
    StripUV *uv_normal;
    StripUVD8 *uv_colored;
} ChunkFunctions;

extern VertexTransform *_njCnkVertexFunc[];
extern ChunkFunctions _njCnkFunction[];
extern ChunkFunctions _njCnkFunctionClip[];

#endif
