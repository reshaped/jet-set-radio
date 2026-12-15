#include <kamui.h>
#include <machine.h>
#include "ninja/njcnksimplebuf.h"
#ifdef NONMATCHING
#include "ninja/njcnkparams.h"
#endif

extern Float _nj_cnk_simple_bump_tex_vector_[6];
/* SIMPLE_LIGHT is the light, the first field of the CnkVertexParams
 * _nj_vertex_simple. the original declares _nj_vertex_simple as that field
 * alone, an NJS_VECTOR at the same address */
#ifdef NONMATCHING
extern CnkVertexParams _nj_vertex_simple;
#define SIMPLE_LIGHT _nj_vertex_simple.light
#else
extern NJS_VECTOR _nj_vertex_simple;
#define SIMPLE_LIGHT _nj_vertex_simple
#endif
extern Uint32 _nj_cnk_simple_bump_lt_color_;

Uint32 njCnkSimpleBumpLight(NJS_VECTOR *);

#ifdef BUMP_CLIP
/* njCnkSimpleTextureBumpNearClip sends the same two words with each vertex it
 * makes */
static Uint32 bump_light, bump_color;

Uint32 *njCnkSimpleTextureBumpNearClip(NJS_CNK_SIMPLE_BUF *,
                                       NJS_CNK_SIMPLE_BUF *,
                                       NJS_CNK_SIMPLE_BUF *, Uint32 *, Float,
                                       Float, Float, Float, Float, Float, Float,
                                       Float);
#endif

#define EMIT_BUMP(vertex, cmd, texU, texV)                                     \
    {                                                                          \
        pos = &(vertex)->x;                                                    \
        x = *pos++;                                                            \
        y = *pos++;                                                            \
        ooz = *pos;                                                            \
        sq += 8;                                                               \
        *--sq = bump_light;                                                    \
        *--sq = bump_color;                                                    \
        *(Float *)--sq = (texV);                                               \
        *(Float *)--sq = (texU);                                               \
        *(Float *)--sq = ooz;                                                  \
        *(Float *)--sq = y;                                                    \
        *(Float *)--sq = x;                                                    \
        *--sq = (cmd);                                                         \
        prefetch(sq);                                                          \
        sq += 8;                                                               \
        emitted++;                                                             \
    }

/* draw textured strips for a bump map. every vertex takes the same two color
 * words. one is the bump light's color, and one the light's direction from
 * njCnkSimpleBumpLight */
#ifdef BUMP_CLIP
Uint32 *njCnkSimpleTextureBumpClip(
#else
Uint32 *njCnkSimpleTextureBump(
#endif
    Sint16 *list, NJS_CNK_SIMPLE_BUF *vertices, Uint32 strips, Uint32 *sq,
    Float ambient, Float uv_scale)
{
    register NJS_CNK_SIMPLE_BUF *a, *b, *c;
    register Float *pos;
    register Float x, y, ooz;
    register Float u0, v0, u1, v1, u2, v2;
    register Int n, drawn, calculated, emitted;
    register Uint32 user;
    register Float mirror, winding, area;
#ifdef BUMP_CLIP
    register Int clip;
#else
    Uint32 bump_light, bump_color;
#endif
    NJS_VECTOR light[1];
    Float normal[3];
    NJS_MATRIX basis, model;
    Float(*matrix)[4];
    Float *u, *v;

    /* u and v are the texture chunk's two bump vectors. basis holds u x v, -u
     * and v as rows, multiplied with the matrix in XMTRX. light's x, y and z
     * are SIMPLE_LIGHT's inner products with those rows, normalized */
    u = &_nj_cnk_simple_bump_tex_vector_[0];
    v = &_nj_cnk_simple_bump_tex_vector_[3];
    matrix = (Float(*)[4])model;
    st_ext(matrix);

    normal[0] = u[1] * v[2] - u[2] * v[1];
    normal[1] = u[2] * v[0] - u[0] * v[2];
    normal[2] = u[0] * v[1] - u[1] * v[0];
    basis[0] = normal[0];
    basis[1] = normal[1];
    basis[2] = normal[2];
    basis[3] = 0.0F;
    basis[4] = -u[0];
    basis[5] = -u[1];
    basis[6] = -u[2];
    basis[7] = 0.0F;
    basis[8] = v[0];
    basis[9] = v[1];
    basis[10] = v[2];
    basis[11] = 0.0F;
    basis[12] = 0.0F;
    basis[13] = 0.0F;
    basis[14] = 0.0F;
    basis[15] = 1.0F;
    njMultiMatrix(&basis, &model);

    light->x = basis[0] * SIMPLE_LIGHT.x + basis[1] * SIMPLE_LIGHT.y +
               basis[2] * SIMPLE_LIGHT.z;
    light->y = basis[4] * SIMPLE_LIGHT.x + basis[5] * SIMPLE_LIGHT.y +
               basis[6] * SIMPLE_LIGHT.z;
    light->z = basis[8] * SIMPLE_LIGHT.x + basis[9] * SIMPLE_LIGHT.y +
               basis[10] * SIMPLE_LIGHT.z;
    njUnitVector(light);
    bump_color = _nj_cnk_simple_bump_lt_color_;
    bump_light = njCnkSimpleBumpLight(light);

    prefetch(list + 3);
    /* strips' bits 14 and 15 count the Sint16s of user data after a triangle */
    user = (strips >> 14) & 3;
    strips &= 0x3fff;
    calculated = drawn = 0;
    mirror = 1.0F;
    if (_nj_control_3d_flag_ & NJD_CONTROL_3D_MIRROR_MODEL) {
        mirror = -1.0F;
    }
    do {
        n = *list++;
        a = &vertices[*list++];
        prefetch(a);
        winding = mirror;
        if (n < 0) {
            n = -n;
            winding = -winding;
        }
        calculated += n;
        n -= 2;
        emitted = 0;
        u0 = *list++ * uv_scale;
        v0 = *list++ * uv_scale;
        b = &vertices[*list++];
        prefetch(b);
        u1 = *list++ * uv_scale;
        v1 = *list++ * uv_scale;
        do {
            c = &vertices[*list++];
            prefetch(c);
            u2 = *list++ * uv_scale;
            v2 = *list++ * uv_scale;

#ifdef BUMP_CLIP
            clip = 0;
            if (a->z <= 1.0F || b->z <= 1.0F || c->z <= 1.0F) {
                clip = 1;
                /* a positive area, as a back face has, ends the open strip */
                area = 1.0F;
            } else {
                area = ((b->x - a->x) * (c->y - b->y) -
                        (b->y - a->y) * (c->x - b->x)) *
                       winding;
            }
#else
            area = ((a->y - b->y) * (c->x - b->x) -
                    (a->x - b->x) * (c->y - b->y)) *
                   winding;
#endif
            if (area < 0.0F) {
                if (!emitted) {
                    EMIT_BUMP(a, KM_VERTEXPARAM_NORMAL, u0, v0);
                }
                EMIT_BUMP(b, KM_VERTEXPARAM_NORMAL, u1, v1);
            } else if (emitted) {
                EMIT_BUMP(b, KM_VERTEXPARAM_ENDOFSTRIP, u1, v1);
                drawn += emitted;
                emitted = 0;
            }
#ifdef BUMP_CLIP
            if (clip) {
                if (a->z > 1.0F || b->z > 1.0F || c->z > 1.0F) {
                    sq = njCnkSimpleTextureBumpNearClip(
                        a, b, c, sq, u0, v0, u1, v1, u2, v2, ambient, winding);
                }
            }
#endif
            list += user;
            prefetch(list + 3);
            winding = -winding;
            a = b;
            b = c;
            u0 = u1;
            v0 = v1;
            u1 = u2;
            v1 = v2;
        } while (--n);
        if (emitted) {
            EMIT_BUMP(c, KM_VERTEXPARAM_ENDOFSTRIP, u2, v2);
            drawn += emitted;
        }
    } while (--strips);
    _nj_draw_polygon_ += drawn;
    _nj_calc_polygon_ += calculated;
    return sq;
}
