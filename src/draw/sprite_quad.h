#ifndef JGR_SPRITE_QUAD_H
#define JGR_SPRITE_QUAD_H

#include "draw/sprites.h"
#include "motion/vec3.h"
#ifdef NONMATCHING
#include <sg_xpt.h>
#include <njtypes.h>
#undef UV
#endif

/* a sprite ready to draw. the pivot is a fraction of each size, from the top
 * left corner. x and y place that corner as it lies before the quad turns
 * by angle about the pivot */
typedef struct {
    float width, height, pivot_x, pivot_y;
    float u0, v0, u1, v1;
    short flags;
    unsigned short texture;
    float x, y, depth, scale_x, scale_y;
    int angle;
    unsigned colors[4];
} SpriteQuad;

#ifdef NONMATCHING
typedef NJS_POINT2 SpritePoint;
typedef NJS_TEXTURE_VTX SpriteVertex;
#else
typedef struct {
    float x, y;
} SpritePoint;

typedef struct {
    float x, y, z, u, v;
    unsigned col;
} SpriteVertex;
#endif

/* draw count vertices as a strip in model space, from the current texture.
 * the strip goes to the translucent list where translucent is nonzero, and
 * else to the opaque. the port declares it with Ninja's types */
#ifdef NONMATCHING
void njDrawTexture3DEx(NJS_TEXTURE_VTX *vertices, Int count, Int translucent);
#else
void njDrawTexture3DEx(SpriteVertex *vertices, int count, int translucent);
#endif

enum { CLIP_DISABLE = 0, CLIP_INSIDE = 2 };
/* clip must point to the upper left and the lower right corner, in 32-pixel
 * tiles. every mode reads them, CLIP_DISABLE included. CLIP_INSIDE draws only
 * inside them */
void njUserClipping(int mode, SpritePoint *clip);

#if defined(DREAMCAST) && SHINE_SCENERY
/* Pair around sprite draws only. Leave the modifier lists untouched. */
void sprite_clip(int mode, SpritePoint *clip);
#else
#define sprite_clip njUserClipping
#endif

/* draw count vertices as a strip in screen space, from the texture whose
 * global index is texture */
void njDrawTexture(SpriteVertex *vertices, int count, int texture, int flags);
/* the quad of list's sprite index. the list's scale and angle move the sprite
 * about the list's origin. its depth is the list's plus
 * priority / SPRITE_PRIORITY_MAX */
void prepare_sprite(SpriteQuad *out, SpriteList *list, int index);
/* draw the quad from texture quad->texture of the current list. each
 * vertex's z is -1 / depth, so depth must not be 0 */
void draw_sprite_quad(SpriteQuad *quad);
/* turn src by angle about the origin */
void rotate_sprite_point(SpritePoint *dst, SpritePoint *src, int angle);
/* mirror the corners' u and v across each axis flags names, and return
 * whether it names one. the colors stay with their corners */
int flip_sprite_uv(SpriteVertex v[4], short flags);
/* point's place on the screen, in pixels, under matrix. a null matrix is the
 * current one */
#ifdef NONMATCHING
void njProjectScreen(NJS_MATRIX *matrix, Vec3 *point, SpritePoint *screen);
#else
void njProjectScreen(float matrix[4][4], Vec3 *point, SpritePoint *screen);
#endif

#endif
