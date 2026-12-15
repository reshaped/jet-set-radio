#ifndef JGR_TEXTURE_REGION_H
#define JGR_TEXTURE_REGION_H

#include "runtime.h"
#include "draw/texture_buffer.h"

/* a region is the rectangle between the corners x0, y0 and x1, y1, in pixels.
 * REGION_LOW and REGION_HIGH below round and clip its edges */

/* load the region of the array of list's texture index into the texture. the
 * call leaves list Ninja's current list. Ninja refuses an empty region, which
 * upload_texture_region doesn't check for */
void upload_texture_region(TextureList *list, unsigned index, float x0,
                           float y0, float x1, float y1);
/* copy_texture_region copies a region of one texture's array to the same
 * place in another's. copy_texture_nonzero does too, but skips each pixel that
 * is 0 in the source. neither uploads. the region is clipped to the source
 * alone. both arrays are indexed by the source's width. the destination must
 * have that width, and rows enough for the region */
void copy_texture_nonzero(TextureList *dest, unsigned dest_index,
                          TextureList *source, unsigned source_index, float x0,
                          float y0, float x1, float y1);
void copy_texture_region(TextureList *dest, unsigned dest_index,
                         TextureList *source, unsigned source_index, float x0,
                         float y0, float x1, float y1);

float floorf(float x);

/* the grid a region's edges round out to, in pixels */
#define REGION_GRID 32.0F

/* a region's two edges on one axis, from two coordinates in either order.
 * REGION_LOW is the lesser rounded down to the grid, and REGION_HIGH the
 * greater rounded up. each is then clipped to 0 through n, the texture's size
 * on the axis. a region stops short of its high edge. REGION_HIGH rounds in
 * double, through runtime.h's ceil */
#define REGION_MIN(a, b) ((a) < (b) ? (a) : (b))
#define REGION_MAX(a, b) ((a) > (b) ? (a) : (b))
#define REGION_CLIP(x, n) REGION_MIN(REGION_MAX((x), 0.0F), (n))
#define REGION_LOW(a, b, n)                                                    \
    REGION_CLIP(floorf(REGION_MIN(a, b) * (1.0F / REGION_GRID)) * REGION_GRID, \
                n)
#define REGION_HIGH(a, b, n)                                                   \
    REGION_CLIP(ceil(REGION_MAX(a, b) * (1.0F / REGION_GRID)) * REGION_GRID, n)

#endif
