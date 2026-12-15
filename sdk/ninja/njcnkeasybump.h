#ifndef NJCNKEASYBUMP_H
#define NJCNKEASYBUMP_H

#include <machine.h>
#include <kamui.h>
#include "ninja/njcnkeasyvertex.h"
#ifdef NONMATCHING
#include "ninja/njcnkparams.h"
#endif

extern Float _nj_cnk_easy_bump_tex_vector_[6];
#ifdef NONMATCHING
extern CnkVertexParams _nj_vertex_easy;
#define EASY_LIGHT _nj_vertex_easy.light
#else
extern NJS_VECTOR _nj_vertex_easy;
#define EASY_LIGHT _nj_vertex_easy
#endif
extern Uint32 _nj_cnk_easy_bump_lt_color_;
Uint32 njCnkEasyBumpLight(NJS_VECTOR *light);

/* the light the easy bump strips share. the current matrix takes the
 * texture's basis into view space. the basis is the normal S x T, -S and T.
 * light takes EASY_LIGHT along those three axes, as a unit vector. diffuse
 * takes _nj_cnk_easy_bump_lt_color_, and specular njCnkEasyBumpLight's color
 * for light. every vertex of the strip list takes that one pair */
#define BUMP_LIGHTING()                                                        \
    NJS_VECTOR light[1];                                                       \
    Float normal[3];                                                           \
    NJS_MATRIX matrix, current;                                                \
    Float *s, *t;                                                              \
    Float(*cur)[4];                                                            \
    s = &_nj_cnk_easy_bump_tex_vector_[0];                                     \
    t = &_nj_cnk_easy_bump_tex_vector_[3];                                     \
    cur = (Float(*)[4])current;                                                \
    st_ext(cur);                                                               \
                                                                               \
    normal[0] = s[1] * t[2] - s[2] * t[1];                                     \
    normal[1] = s[2] * t[0] - s[0] * t[2];                                     \
    normal[2] = s[0] * t[1] - s[1] * t[0];                                     \
                                                                               \
    matrix[0] = normal[0];                                                     \
    matrix[1] = normal[1];                                                     \
    matrix[2] = normal[2];                                                     \
    matrix[3] = 0.0F;                                                          \
    matrix[4] = -s[0];                                                         \
    matrix[5] = -s[1];                                                         \
    matrix[6] = -s[2];                                                         \
    matrix[7] = 0.0F;                                                          \
    matrix[8] = t[0];                                                          \
    matrix[9] = t[1];                                                          \
    matrix[10] = t[2];                                                         \
    matrix[11] = 0.0F;                                                         \
    matrix[12] = 0.0F;                                                         \
    matrix[13] = 0.0F;                                                         \
    matrix[14] = 0.0F;                                                         \
    matrix[15] = 1.0F;                                                         \
    njMultiMatrix(&matrix, &current);                                          \
                                                                               \
    light->x = matrix[0] * EASY_LIGHT.x + matrix[1] * EASY_LIGHT.y +           \
               matrix[2] * EASY_LIGHT.z;                                       \
    light->y = matrix[4] * EASY_LIGHT.x + matrix[5] * EASY_LIGHT.y +           \
               matrix[6] * EASY_LIGHT.z;                                       \
    light->z = matrix[8] * EASY_LIGHT.x + matrix[9] * EASY_LIGHT.y +           \
               matrix[10] * EASY_LIGHT.z;                                      \
    njUnitVector(light);                                                       \
    diffuse = _nj_cnk_easy_bump_lt_color_;                                     \
    specular = njCnkEasyBumpLight(light)

#define BUMP_VERTEX(u, v, command)                                             \
    sq += 8;                                                                   \
    *--sq = specular;                                                          \
    *--sq = diffuse;                                                           \
    *(Float *)--sq = v;                                                        \
    *(Float *)--sq = u;                                                        \
    *(Float *)--sq = ooz;                                                      \
    *(Float *)--sq = y;                                                        \
    *(Float *)--sq = x;                                                        \
    *--sq = command;                                                           \
    prefetch(sq);                                                              \
    sq += 8

#endif
