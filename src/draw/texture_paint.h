#ifndef JGR_TEXTURE_PAINT_H
#define JGR_TEXTURE_PAINT_H

#include "draw/texture_region.h"
#include "draw/sprite_quad.h"

/* the ARGB4444 pixel of a packed ARGB color, from the high four bits of each
 * channel. it evaluates color four times */
#define ARGB4444_PIXEL(color)                                                  \
    ((((color) & 0xf0000000) >> 16) | (((color) & 0x00f00000) >> 12) |         \
     (((color) & 0x0000f000) >> 8) | (((color) & 0x000000f0) >> 4))

/* a fill's pattern is a 4 by 4 mask of the pixels it writes. the mask repeats
 * from the texture's top left corner. bit 15 is the mask's top left pixel. the
 * bits below it run along each row in turn, to bit 0 at the bottom right. the
 * texture's row y uses the mask's row y & 3. that row starts 4 * (y & 3) bits
 * below bit 15. PATTERN_BIT is the bit of column x in the mask row that starts
 * row_bit_offset bits below bit 15 */
#define PATTERN_BIT(x, row_bit_offset)                                         \
    (0x8000 >> ((row_bit_offset) + ((x) & 3)))

/* each fill below writes color, as ARGB4444_PIXEL makes it, into the array of
 * list's texture index. it writes the pixels its shape covers and pattern
 * selects, and clips the shape to the texture. coordinates count pixels from
 * the top left corner. no fill uploads the array */

/* fill the triangle a, b, c, its edges included */
/* @bug the original's fill_texture_triangle can paint stray pixels in the
 * texture's first or last row, as texture_triangle.c says */
void fill_texture_triangle(TextureList *list, unsigned index, float ax,
                           float ay, float bx, float by, float cx, float cy,
                           unsigned color, unsigned pattern);
/* fill the rectangle between two opposite corners, in either order. it stops
 * short of the greater x and the greater y */
void fill_texture_rectangle(TextureList *list, unsigned index, float x0,
                            float y0, float x1, float y1, unsigned color,
                            unsigned pattern);
/* fill a triangle from points[0] and each two successive points after it.
 * fewer than three points fill nothing */
void fill_texture_fan(TextureList *list, unsigned index, SpritePoint *points,
                      unsigned count, unsigned color, unsigned pattern);

#endif
