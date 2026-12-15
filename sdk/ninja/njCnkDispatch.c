#include "ninja/njcnkdispatch.h"
#include "ninja/njkamui.h"

extern VertexTransform njCnkVertexSHV, njCnkVertexSHVN, njCnkVertexV;
extern VertexTransform njCnkVertexVD8, njCnkVertexVUF, njCnkVertexVNF;
extern VertexTransform njCnkVertexVS5, njCnkVertexVS4, njCnkVertexVIN;
extern VertexTransform njCnkVertexVN, njCnkVertexVND8, njCnkVertexVNUF;
extern VertexTransform njCnkVertexVNNF, njCnkVertexVNS5, njCnkVertexVNS4;
extern VertexTransform njCnkVertexVNIN, njCnkVertexVNX, njCnkVertexVNXD8;
extern VertexTransform njCnkVertexVNXUF;

/* the transform of each vertex chunk type, from NJD_VERTOFF up */
VertexTransform *_njCnkVertexFunc[] = {
    njCnkVertexSHV,  njCnkVertexSHVN,  njCnkVertexV,    njCnkVertexVD8,
    njCnkVertexVUF,  njCnkVertexVNF,   njCnkVertexVS5,  njCnkVertexVS4,
    njCnkVertexVIN,  njCnkVertexVN,    njCnkVertexVND8, njCnkVertexVNUF,
    njCnkVertexVNNF, njCnkVertexVNS5,  njCnkVertexVNS4, njCnkVertexVNIN,
    njCnkVertexVNX,  njCnkVertexVNXD8, njCnkVertexVNXUF};

/* a strip draw's four forms. Db draws a triangle that faces away too, and
 * Clip clips a triangle to the near plane */
#define DECLARE(type, name) extern type name, name##Db, name##Clip, name##DbClip
/* a family of strip draws. IL ignores the light, and Flat shades a triangle
 * in one color. Env maps the texture by the vertices' normals */
#define DECLARE_STRIPS(type, name)                                             \
    DECLARE(type, name);                                                       \
    DECLARE(type, name##IL);                                                   \
    DECLARE(type, name##Flat);                                                 \
    DECLARE(type, name##Env);                                                  \
    DECLARE(type, name##ILEnv);                                                \
    DECLARE(type, name##EnvFlat)

DECLARE_STRIPS(Strip, njCnkPolygon);
DECLARE_STRIPS(Strip, njCnkPolygonVN);
DECLARE_STRIPS(StripUV, njCnkTexture);
DECLARE_STRIPS(StripUV, njCnkTextureVN);
DECLARE(StripD8, njCnkPolygonD8);
DECLARE(StripD8, njCnkPolygonD8Env);
DECLARE(StripUVD8, njCnkTextureD8);
DECLARE(StripUVD8, njCnkTextureD8Env);

#define OPAQUE TSP_IGNORE_ALPHA
#define ALPHA (PCW_TRANSLUCENT | TSP_ALPHA)

/* Std stands for no suffix, so that ROW can paste a suffix onto every name */
#define njCnkPolygonStd njCnkPolygon
#define njCnkPolygonVNStd njCnkPolygonVN
#define njCnkPolygonD8Std njCnkPolygonD8
#define njCnkTextureStd njCnkTexture
#define njCnkTextureVNStd njCnkTextureVN
#define njCnkTextureD8Std njCnkTextureD8

/* one row of a table: two color modes, each with three draws. the first are
 * for strips without UVs, and the second for strips with them.
 *
 * bits holds the color mode's list bits and its Gouraud bit. spec is the
 * offset color bit, which only a textured mode takes. mapped makes the strips
 * without UVs textured too. shade is the suffix of the row's draws, and d8 the
 * suffix of its D8 draws. a D8 draw has no IL or Flat form: an argument tells
 * it whether to light */
#define ROW(bits, mapped, spec, shade, d8)                                     \
    {(bits) | ((mapped) ? COLOR_MODE_TEXTURE | (spec) : 0),                    \
     njCnkPolygon##shade,                                                      \
     njCnkPolygonVN##shade,                                                    \
     njCnkPolygonD8##d8,                                                       \
     (bits) | COLOR_MODE_TEXTURE | (spec),                                     \
     njCnkTexture##shade,                                                      \
     njCnkTextureVN##shade,                                                    \
     njCnkTextureD8##d8}

/* the rows of a strip's flag bits 0 and 1. bit 0, ignore light, takes the
 * unlit draws, and Gouraud shading even where bits is flat. bit 1, ignore
 * specular, takes no offset color */
#define FOUR(bits, mapped, lit, unlit, d8)                                     \
    ROW(bits, mapped, PCW_OFFSET, lit, d8),                                    \
        ROW((bits) | COLOR_MODE_GOURAUD, mapped, PCW_OFFSET, unlit, d8),       \
        ROW(bits, mapped, 0, lit, d8),                                         \
        ROW((bits) | COLOR_MODE_GOURAUD, mapped, 0, unlit, d8)
/* flag bit 2, ignore ambient, changes no draw or mode: the same four rows */
#define GROUP(bits, mapped, lit, unlit, d8)                                    \
    FOUR(bits, mapped, lit, unlit, d8), FOUR(bits, mapped, lit, unlit, d8)
/* flag bit 3, use alpha, takes the translucent list's mode */
#define BLENDS(flags, mapped, lit, unlit, d8)                                  \
    GROUP(OPAQUE | (flags), mapped, lit, unlit, d8),                           \
        GROUP(ALPHA | (flags), mapped, lit, unlit, d8)

/* a strip's color modes and draws, by its flags. the flags are the high byte
 * of its header, from 0 to 127. flag bit 4 is double-sided, bit 5 flat and bit
 * 6 environment-mapped */
ChunkFunctions _njCnkFunction[] = {
    BLENDS(COLOR_MODE_GOURAUD, 0, Std, IL, Std),
    BLENDS(COLOR_MODE_GOURAUD, 0, Db, ILDb, Db),
    BLENDS(0, 0, Flat, IL, Std),
    BLENDS(0, 0, FlatDb, ILDb, Db),
    BLENDS(COLOR_MODE_GOURAUD, 1, Env, ILEnv, Env),
    BLENDS(COLOR_MODE_GOURAUD, 1, EnvDb, ILEnvDb, EnvDb),
    BLENDS(0, 1, EnvFlat, ILEnv, Env),
    BLENDS(0, 1, EnvFlatDb, ILEnvDb, EnvDb)};

/* the same with the Clip draws, for a model in which a vertex was clipped */
ChunkFunctions _njCnkFunctionClip[] = {
    BLENDS(COLOR_MODE_GOURAUD, 0, Clip, ILClip, Clip),
    BLENDS(COLOR_MODE_GOURAUD, 0, DbClip, ILDbClip, DbClip),
    BLENDS(0, 0, FlatClip, ILClip, Clip),
    BLENDS(0, 0, FlatDbClip, ILDbClip, DbClip),
    BLENDS(COLOR_MODE_GOURAUD, 1, EnvClip, ILEnvClip, EnvClip),
    BLENDS(COLOR_MODE_GOURAUD, 1, EnvDbClip, ILEnvDbClip, EnvDbClip),
    BLENDS(0, 1, EnvFlatClip, ILEnvClip, EnvClip),
    BLENDS(0, 1, EnvFlatDbClip, ILEnvDbClip, EnvDbClip)};
