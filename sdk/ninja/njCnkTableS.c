#include "ninja/njcnksimpletable.h"

SimpleTransform njCnkSimpleVertexSHV;
SimpleTransform njCnkSimpleVertexSHVN;
SimpleTransform njCnkSimpleVertexV;
SimpleTransform njCnkSimpleVertexVD8;
SimpleTransform njCnkSimpleVertexV1;
SimpleTransform njCnkSimpleVertexVS5;
SimpleTransform njCnkSimpleVertexVS4;
SimpleTransform njCnkSimpleVertexVI;
SimpleTransform njCnkSimpleVertexVN;
SimpleTransform njCnkSimpleVertexVND8;
SimpleTransform njCnkSimpleVertexVN1;
SimpleTransform njCnkSimpleVertexVNS5;
SimpleTransform njCnkSimpleVertexVNS4;
SimpleTransform njCnkSimpleVertexVNI;
SimpleTransform njCnkSimpleVertexVNX;
SimpleTransform njCnkSimpleVertexVNXD8;
SimpleTransform njCnkSimpleVertexVNX1;

#define DECLARE_STRIPS(poly_i, poly, tex_i, tex)                               \
    SimplePolygonI poly_i;                                                     \
    SimplePolygon poly;                                                        \
    SimpleTextureI tex_i;                                                      \
    SimpleTexture tex

DECLARE_STRIPS(njCnkSimplePolygon, njCnkSimplePolygonD8, njCnkSimpleTexture,
               njCnkSimpleTextureD8);
DECLARE_STRIPS(njCnkSimplePolygonDb, njCnkSimplePolygonD8Db,
               njCnkSimpleTextureDb, njCnkSimpleTextureD8Db);
DECLARE_STRIPS(njCnkSimplePolygonEnv, njCnkSimplePolygonD8Env,
               njCnkSimpleTextureEnv, njCnkSimpleTextureD8Env);
DECLARE_STRIPS(njCnkSimplePolygonEnvDb, njCnkSimplePolygonD8EnvDb,
               njCnkSimpleTextureEnvDb, njCnkSimpleTextureD8EnvDb);
DECLARE_STRIPS(njCnkSimplePolygonClip, njCnkSimplePolygonD8Clip,
               njCnkSimpleTextureClip, njCnkSimpleTextureD8Clip);
DECLARE_STRIPS(njCnkSimplePolygonDbClip, njCnkSimplePolygonD8DbClip,
               njCnkSimpleTextureDbClip, njCnkSimpleTextureD8DbClip);
DECLARE_STRIPS(njCnkSimplePolygonEnvClip, njCnkSimplePolygonD8EnvClip,
               njCnkSimpleTextureEnvClip, njCnkSimpleTextureD8EnvClip);
DECLARE_STRIPS(njCnkSimplePolygonEnvDbClip, njCnkSimplePolygonD8EnvDbClip,
               njCnkSimpleTextureEnvDbClip, njCnkSimpleTextureD8EnvDbClip);
SimpleTextureI njCnkSimpleTextureBump;
SimpleTextureI njCnkSimpleTextureBumpClip;

/* a row for each vertex chunk type from NJD_VERTOFF on: the transform
 * njCnkSimpleVlist calls, and intens. intens 1 says the transform leaves a
 * float intensity in inten. njCnkSimplePlist then draws with a
 * _njCnkFunctionS row's poly_intens or tex_intens. intens 0 says it leaves a
 * packed color, drawn with poly or tex. njCnkSimpleVlist calls
 * njCnkSimpleVertexVNNF itself, to pass it the chunk's header. it reads only
 * intens from that row */
SimpleVertex _njCnkVertexFuncTableS[19] = {
    /* @bug this row selects the packed-color strips, but njCnkSimpleVertexSHV
     * leaves the float 1.0 in inten. the strips draw 1.0's bits, 0x3f800000,
     * as a packed color */
    {njCnkSimpleVertexSHV, 0},
    {njCnkSimpleVertexSHVN, 1},
    {njCnkSimpleVertexV, 1},
    {njCnkSimpleVertexVD8, 0},
    {njCnkSimpleVertexV1, 1},
    {njCnkSimpleVertexV1, 1},
    {njCnkSimpleVertexVS5, 0},
    {njCnkSimpleVertexVS4, 0},
    {njCnkSimpleVertexVI, 0},
    {njCnkSimpleVertexVN, 1},
    {njCnkSimpleVertexVND8, 0},
    {njCnkSimpleVertexVN1, 1},
    {(SimpleTransform *)njCnkSimpleVertexVNNF, 1},
    {njCnkSimpleVertexVNS5, 0},
    {njCnkSimpleVertexVNS4, 0},
    {njCnkSimpleVertexVNI, 0},
    {njCnkSimpleVertexVNX, 1},
    {njCnkSimpleVertexVNXD8, 0},
    {njCnkSimpleVertexVNX1, 1}};

/* a row of SimpleFunctions: a color mode and a strip function for each of
 * four kinds of strip. poly_i and poly draw strips without UVs, and tex_i and
 * tex strips with them. poly_i and tex_i take float intensities, and poly and
 * tex packed colors. under env, the poly strips take textured modes too, for
 * their UVs come from the normals. spec, COLOR_MODE_OFFSET or 0, adds the
 * vertices' spec words to a strip's color. it reaches only the textured
 * intensity modes */
#define STRIP(mode, env, spec, poly_i, poly, tex_i, tex)                       \
    {(mode) | COLOR_MODE_INTENSITY |                                           \
         ((env) ? COLOR_MODE_TEXTURE | (spec) : 0),                            \
     (mode) | ((env) ? COLOR_MODE_TEXTURE : 0),                                \
     poly_i,                                                                   \
     poly,                                                                     \
     (mode) | COLOR_MODE_TEXTURE | COLOR_MODE_INTENSITY | (spec),              \
     (mode) | COLOR_MODE_TEXTURE,                                              \
     tex_i,                                                                    \
     tex}

/* the eight rows for bits 0 to 2 of a strip's flags. njCnkSimplePlist names
 * the bits IGNORE_LIGHT, IGNORE_SPECULAR and IGNORE_AMBIENT. only
 * IGNORE_SPECULAR changes a row: it leaves COLOR_MODE_OFFSET out of the
 * modes */
#define LIGHTS(mode, env, poly_i, poly, tex_i, tex)                            \
    STRIP(mode, env, COLOR_MODE_OFFSET, poly_i, poly, tex_i, tex),             \
        STRIP(mode, env, COLOR_MODE_OFFSET, poly_i, poly, tex_i, tex),         \
        STRIP(mode, env, 0, poly_i, poly, tex_i, tex),                         \
        STRIP(mode, env, 0, poly_i, poly, tex_i, tex),                         \
        STRIP(mode, env, COLOR_MODE_OFFSET, poly_i, poly, tex_i, tex),         \
        STRIP(mode, env, COLOR_MODE_OFFSET, poly_i, poly, tex_i, tex),         \
        STRIP(mode, env, 0, poly_i, poly, tex_i, tex),                         \
        STRIP(mode, env, 0, poly_i, poly, tex_i, tex)

/* the sixteen rows for bits 0 to 3 of a strip's flags. bit 3, USE_ALPHA,
 * picks the translucent list's modes over the opaque list's. mask is SMOOTH,
 * or FLAT to take COLOR_MODE_GOURAUD out of the modes */
#define GROUP(mask, env, poly_i, poly, tex_i, tex)                             \
    LIGHTS(COLOR_MODE_OPAQUE &(mask), env, poly_i, poly, tex_i, tex),          \
        LIGHTS(COLOR_MODE_TRANS &(mask), env, poly_i, poly, tex_i, tex)
#define SMOOTH (~0)
#define FLAT (~COLOR_MODE_GOURAUD)

/* njCnkSimplePlist's color modes and strip functions, by a strip chunk's
 * flags. the flags are the high byte of the chunk's header. bits 4, 5 and 6
 * pick the group: double-sided, flat and environment-mapped */
SimpleFunctions _njCnkFunctionS[128] = {
    GROUP(SMOOTH, 0, njCnkSimplePolygon, njCnkSimplePolygonD8,
          njCnkSimpleTexture, njCnkSimpleTextureD8),
    GROUP(SMOOTH, 0, njCnkSimplePolygonDb, njCnkSimplePolygonD8Db,
          njCnkSimpleTextureDb, njCnkSimpleTextureD8Db),
    GROUP(FLAT, 0, njCnkSimplePolygon, njCnkSimplePolygonD8, njCnkSimpleTexture,
          njCnkSimpleTextureD8),
    GROUP(FLAT, 0, njCnkSimplePolygonDb, njCnkSimplePolygonD8Db,
          njCnkSimpleTextureDb, njCnkSimpleTextureD8Db),
    GROUP(SMOOTH, 1, njCnkSimplePolygonEnv, njCnkSimplePolygonD8Env,
          njCnkSimpleTextureEnv, njCnkSimpleTextureD8Env),
    GROUP(SMOOTH, 1, njCnkSimplePolygonEnvDb, njCnkSimplePolygonD8EnvDb,
          njCnkSimpleTextureEnvDb, njCnkSimpleTextureD8EnvDb),
    GROUP(FLAT, 1, njCnkSimplePolygonEnv, njCnkSimplePolygonD8Env,
          njCnkSimpleTextureEnv, njCnkSimpleTextureD8Env),
    GROUP(FLAT, 1, njCnkSimplePolygonEnvDb, njCnkSimplePolygonD8EnvDb,
          njCnkSimpleTextureEnvDb, njCnkSimpleTextureD8EnvDb)};

/* the same rows with the strip functions that clip at the near plane.
 * njCnkSimplePlist calls them when the vertex transforms counted any vertex.
 * it takes the color modes from _njCnkFunctionS either way */
SimpleFunctions _njCnkFunctionClipS[128] = {
    GROUP(SMOOTH, 0, njCnkSimplePolygonClip, njCnkSimplePolygonD8Clip,
          njCnkSimpleTextureClip, njCnkSimpleTextureD8Clip),
    GROUP(SMOOTH, 0, njCnkSimplePolygonDbClip, njCnkSimplePolygonD8DbClip,
          njCnkSimpleTextureDbClip, njCnkSimpleTextureD8DbClip),
    GROUP(FLAT, 0, njCnkSimplePolygonClip, njCnkSimplePolygonD8Clip,
          njCnkSimpleTextureClip, njCnkSimpleTextureD8Clip),
    GROUP(FLAT, 0, njCnkSimplePolygonDbClip, njCnkSimplePolygonD8DbClip,
          njCnkSimpleTextureDbClip, njCnkSimpleTextureD8DbClip),
    GROUP(SMOOTH, 1, njCnkSimplePolygonEnvClip, njCnkSimplePolygonD8EnvClip,
          njCnkSimpleTextureEnvClip, njCnkSimpleTextureD8EnvClip),
    GROUP(SMOOTH, 1, njCnkSimplePolygonEnvDbClip, njCnkSimplePolygonD8EnvDbClip,
          njCnkSimpleTextureEnvDbClip, njCnkSimpleTextureD8EnvDbClip),
    GROUP(FLAT, 1, njCnkSimplePolygonEnvClip, njCnkSimplePolygonD8EnvClip,
          njCnkSimpleTextureEnvClip, njCnkSimpleTextureD8EnvClip),
    GROUP(FLAT, 1, njCnkSimplePolygonEnvDbClip, njCnkSimplePolygonD8EnvDbClip,
          njCnkSimpleTextureEnvDbClip, njCnkSimpleTextureD8EnvDbClip)};

SimpleTextureI *_njCnkBumpFunctionS[] = {njCnkSimpleTextureBump};
SimpleTextureI *_njCnkBumpFunctionClipS[] = {njCnkSimpleTextureBumpClip};
