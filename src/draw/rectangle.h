#ifndef JGR_RECTANGLE_H
#define JGR_RECTANGLE_H

#include "draw/sprite_quad.h"

/* attributes of Ninja's 2D and 3D polygon draws */
#define NJD_FILL 0x00000020
#define NJD_TRANSPARENT 0x00000040
#define NJD_USE_TEXTURE 0x80000000

/* a 2D polygon's texture coordinate */
typedef struct {
    short u, v;
} UV;
/* a UV's u or v at the texture's right or bottom edge. they count 256ths of
 * the texture's width and height */
#define UV_SIDE 256

typedef struct {
    SpritePoint *points;
    unsigned *colors;
    UV *uv;
    int count;
} Polygon2D;

#ifndef DC_ENGINE_SDK_TU
void njDrawPolygon2D(Polygon2D *polygon, int count, float depth,
                     unsigned flags);
#endif

/* draw the rectangle in color through njDrawPolygon2D, which takes depth and
 * flags. under NJD_USE_TEXTURE the rectangle shows one whole texture */
void draw_rectangle(float left, float top, float right, float bottom,
                    float depth, unsigned color, unsigned flags);

#endif
