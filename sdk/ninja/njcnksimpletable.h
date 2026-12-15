#ifndef NJCNKSIMPLETABLE_H
#define NJCNKSIMPLETABLE_H

#include "ninja/njcnkparams.h"
#include "ninja/njcnksimplebuf.h"

/* a simple strip routine sends strips through the store queue. it takes the
 * strips, the NJS_CNK_SIMPLE_BUFs they index, the strip chunk's count word and
 * the queue address. it returns the queue address after the last vertex it
 * sends. the count word's low 14 bits count the strips, at least 1. its bits
 * 14 and 15 count the Sint16s of user data after each triangle's last vertex.
 * a strip starts with its vertex count, at least 3, negated to reverse its
 * facing tests. NJD_CONTROL_3D_MIRROR_MODEL reverses every facing test. each
 * run of triangles drawn in a row goes out as a strip of its own. a routine
 * adds the vertices it reads to _nj_calc_polygon_, and those it sends to
 * _nj_draw_polygon_. a SimplePolygon routine takes D8 vertices, whose two
 * colors go out as they are */
typedef Uint32 *SimplePolygon(Sint16 *, NJS_CNK_SIMPLE_BUF *, Uint32, Uint32 *);
/* a SimplePolygonI routine takes vertices that hold intensities. it sends a
 * vertex with inten plus ambient, never below ambient. a double-sided one
 * sends back faces in runs of their own, with ambient minus inten and spec
 * negated */
typedef Uint32 *SimplePolygonI(Sint16 *, NJS_CNK_SIMPLE_BUF *, Uint32, Uint32 *,
                               Float ambient);
/* a SimpleTexture routine draws a textured strip of D8 vertices. the strip
 * follows each index with a UV pair, which uv_scale scales. an
 * environment-mapped routine makes u and v from nx and ny instead, and leaves
 * uv_scale unread */
typedef Uint32 *SimpleTexture(Sint16 *, NJS_CNK_SIMPLE_BUF *, Uint32, Uint32 *,
                              Float uv_scale);
/* a SimpleTextureI routine lights its vertices as a SimplePolygonI one does.
 * it textures them as a SimpleTexture one does. the bump routines share its
 * type, but read no intensities from their vertices */
typedef Uint32 *SimpleTextureI(Sint16 *, NJS_CNK_SIMPLE_BUF *, Uint32, Uint32 *,
                               Float ambient, Float uv_scale);

/* a row of _njCnkFunctionS or _njCnkFunctionClipS, which a strip chunk's flags
 * index. mode_intens and mode are the njSetkmColorMode modes for poly_intens
 * and poly. tex_mode_intens and tex_mode are those for tex_intens and tex. a
 * routine of _njCnkFunctionClipS draws a triangle that crosses z = 1 through
 * its near clip */
typedef struct {
    Uint32 mode_intens;
    Uint32 mode;
    SimplePolygonI *poly_intens;
    SimplePolygon *poly;
    Uint32 tex_mode_intens;
    Uint32 tex_mode;
    SimpleTextureI *tex_intens;
    SimpleTexture *tex;
} SimpleFunctions;

/* a SimpleTransform routine transforms the vertices params names into
 * NJS_CNK_SIMPLE_BUFs. it returns how many of them lie at the near plane,
 * z = 1, or nearer, which njCnkSimpleVlist adds to _nj_cnk_clip_num_.
 * njCnkSimpleVertexVN alone leaves out a vertex at the plane */
typedef Int SimpleTransform(CnkVertexParams *params);

typedef struct {
    SimpleTransform *vertex;
    Int intens;
} SimpleVertex;

extern SimpleVertex _njCnkVertexFuncTableS[19];
extern SimpleFunctions _njCnkFunctionS[128];
extern SimpleFunctions _njCnkFunctionClipS[128];
extern SimpleTextureI *_njCnkBumpFunctionS[];
extern SimpleTextureI *_njCnkBumpFunctionClipS[];

Int njCnkSimpleVertexVNNF(CnkVertexParams *params, Uint32 head);

#endif
