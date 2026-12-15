#include "draw/sprite_quad.h"
/* the port's arm calls Ninja with Ninja's own types, and the original's with
 * the game's */
#ifdef NONMATCHING
#include <sg_xpt.h>
#include <njtypes.h>

void njUnitMatrix(NJS_MATRIX *m);
void njRotateZ(NJS_MATRIX *m, Angle ang);
void njCalcPoint(NJS_MATRIX *m, NJS_POINT3 *ps, NJS_POINT3 *pd);

void rotate_sprite_point(SpritePoint *dst, SpritePoint *src, int angle)
{
    NJS_MATRIX matrix;
    NJS_POINT3 in, out;
    in.x = src->x;
    in.y = src->y;
    in.z = 0;
    njUnitMatrix(&matrix);
    njRotateZ(&matrix, angle);
    njCalcPoint(&matrix, &in, &out);
    dst->x = out.x;
    dst->y = out.y;
}
#else
#include "draw/matrix.h"
#include "motion/vec3.h"

void njCalcPoint(float matrix[4][4], Vec3 *in, Vec3 *out);

void rotate_sprite_point(SpritePoint *dst, SpritePoint *src, int angle)
{
    float matrix[4][4];
    Vec3 in, out;
    in.x = src->x;
    in.y = src->y;
    in.z = 0;
    njUnitMatrix(matrix);
    njRotateZ(matrix, angle);
    njCalcPoint(matrix, &in, &out);
    dst->x = out.x;
    dst->y = out.y;
}
#endif

static inline void swap_uv(SpriteVertex *a, SpriteVertex *b)
{
    float u = a->u;
    float v = a->v;
    a->u = b->u;
    a->v = b->v;
    b->u = u;
    b->v = v;
}

int flip_sprite_uv(SpriteVertex v[4], short flags)
{
    if (!(flags & (SPRITE_FLIP_X | SPRITE_FLIP_Y))) {
        return 0;
    }
    if (flags & SPRITE_FLIP_X) {
        swap_uv(&v[0], &v[2]);
        swap_uv(&v[1], &v[3]);
    }
    if (flags & SPRITE_FLIP_Y) {
        swap_uv(&v[0], &v[1]);
        swap_uv(&v[2], &v[3]);
    }
    return 1;
}
