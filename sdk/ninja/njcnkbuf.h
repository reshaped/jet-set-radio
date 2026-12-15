#ifndef NJCNKBUF_H
#define NJCNKBUF_H

#include <ninja.h>

/* a chunk vertex as the vertex chunks leave it in _nj_vertex_buf_. it takes
 * 64 bytes, two of the SH-4's 32-byte cache lines. the first line holds clip,
 * the vertex's screen position and its position in view space. dmy1 fills the
 * line's last word. the second line holds vtype, v, the colors and the two
 * flags */
typedef struct {
    Sint32 clip;
    Float sx, sy, ooz;
    NJS_POINT3 p;
    Uint32 dmy1;
    Sint32 vtype;
    NJS_VECTOR v;
    union {
        Uint32 argb[2];
        Float inten[2];
    } col;
    Sint32 NinjaFlag, UserFlag;
} NJS_CNK_VERTEX_BUF;

/* vtype records what colors a vertex's chunk gave it, if any, and whether a
 * normal came with them. only njCnkVertexVNIN writes VTYPE_NORMAL_INTENSITY */
#define VTYPE_NO_COLOR 0
#define VTYPE_COLOR 1
#define VTYPE_NORMAL_COLOR 2
#define VTYPE_NORMAL_INTENSITY 3

/* a VN strip normal's unit, just under 1 / 32768 */
#define NORMAL_SCALE 0.000030517571F

Uint32 njRgbPack(NJS_ARGB *color);
void njRgbAdd1(Uint32 color, NJS_ARGB *out);
void njRgbAdd2(Uint32 diffuse, Uint32 specular, NJS_ARGB *out);
/* set colors[0] and colors[1] to the diffuse and the specular at point, lit by
 * the queued lights. normal is point's normal. a nonzero reverse lights point
 * by normal negated. the specular's alpha is left as it was.
 *
 * the diffuse's r, g and b start from _nj_chunk_light_calc_ambient_'s, or
 * from 0 with _nj_ignore_ambient_flag_ set. the diffuse's alpha and the
 * specular's r, g and b start from 0. njChunkLightLoop adds the lights, and
 * _nj_light_material_.diffuse.a is then added to the diffuse's alpha.
 *
 * with _nj_depth_enable_ set, that alpha fades by the point's z. past
 * _nj_depth_near_ it is multiplied by
 * 1 - (z - _nj_depth_near_) * _nj_depth_range_. from _nj_depth_far_ on it
 * is 0.
 *
 * nothing may read _nj_ptr_chunk_rgb_lt_nml_ once njCalculateChunkLights
 * returns. with reverse nonzero, it points at a copy of the negated normal on
 * the function's stack */
void njCalculateChunkLights(NJS_ARGB *colors, NJS_POINT3 *point,
                            NJS_VECTOR *normal, Int reverse);

#endif
