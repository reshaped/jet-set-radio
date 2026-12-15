#include "draw/texture_paint.h"

#define LAST_CORNERS(middle_x, middle_y, last_x, last_y)                       \
    do {                                                                       \
        x1 = (middle_x);                                                       \
        y1 = (middle_y);                                                       \
        x2 = (last_x);                                                         \
        y2 = (last_y);                                                         \
    } while (0)

#define CLAMP_EDGE(value, lo, hi) REGION_MAX(REGION_MIN(value, hi), lo)

/* whether a half's rows, start to end, reach the texture's rows. the port's
 * arm tests just that */
#ifdef NONMATCHING
#define SPAN_VISIBLE(start, end) ((start) < height && (end) >= 0)
#else
/* @bug the original's or holds for every half, since start is never past end.
 * a half wholly above or below the texture then paints the texture's first or
 * last row. it paints there between its two edges, extended to that row */
#define SPAN_VISIBLE(start, end) ((start) < height || (end) >= 0)
#endif

/* paint the rows start to end of one half. the half lies between a short edge
 * and the long edge, from corner 0 to corner 2. the two edges meet at base_x,
 * base_y. the short edge spans dx in x and dy in y. each row paints from the
 * lesser edge to the greater, both included. it is clamped to xmin and xmax,
 * the triangle's least and greatest x within the texture */
#define PAINT_HALF(start, end, base_x, base_y, dx, dy)                         \
    do {                                                                       \
        if ((dy) != 0 && SPAN_VISIBLE(start, end)) {                           \
            short_slope = (dx) / (dy);                                         \
            long_slope = (x2 - x0) / full;                                     \
            top = CLAMP_EDGE(start, 0.0F, height + (-1.0F));                   \
            bottom = CLAMP_EDGE(end, 0.0F, height + (-1.0F));                  \
            for (y = top; y <= bottom; ++y) {                                  \
                unsigned row_bit_offset;                                       \
                delta = y - (base_y);                                          \
                short_x = short_slope * delta + (base_x);                      \
                long_x = long_slope * delta + (base_x);                        \
                if (short_x < 0 && long_x < 0)                                 \
                    continue;                                                  \
                if (short_x >= width && long_x >= width)                       \
                    continue;                                                  \
                row_bit_offset = (y & 3) * 4;                                  \
                left = CLAMP_EDGE(REGION_MIN(short_x, long_x), xmin,           \
                                  width + (-1.0F));                            \
                right = CLAMP_EDGE(REGION_MAX(short_x, long_x), 0.0F, xmax);   \
                pos = left + y * width;                                        \
                for (x = left; x <= right; ++x) {                              \
                    if (pattern & PATTERN_BIT(x, row_bit_offset))              \
                        pixels[pos] = pixel;                                   \
                    ++pos;                                                     \
                }                                                              \
            }                                                                  \
        }                                                                      \
    } while (0)

void fill_texture_triangle(TextureList *list, unsigned index, float ax,
                           float ay, float bx, float by, float cx, float cy,
                           unsigned color, unsigned pattern)
{
    TextureInfo *info = TEXTURE_AT(list->textures, index)->filename;
    unsigned short *pixels;
    unsigned width, height;
    unsigned left, top, right, bottom;
    unsigned x, y, pos, pixel;
    float delta, full, upper, lower;
    float short_slope, long_slope, short_x, long_x;
    float xmin, xmax;
    float x0, y0, x1, y1, x2, y2;

    /* the port returns for a texture with no array or no size. the original
     * checks neither */
#ifdef NONMATCHING
    {
        int raw_width = TEXINFO_WIDTH(info);
        int raw_height = TEXINFO_HEIGHT(info);
        pixels = TEXINFO_PIXELS(info);
        if (!pixels || raw_width <= 0 || raw_height <= 0) {
            return;
        }
        width = (unsigned)raw_width;
        height = (unsigned)raw_height;
    }
#else
    width = TEXINFO_WIDTH(info);
    height = TEXINFO_HEIGHT(info);
    pixels = TEXINFO_PIXELS(info);
#endif

    /* corners 0, 1 and 2 are a, b and c in order of y, least first */
    if (ay < by) {
        if (ay < cy) {
            x0 = ax;
            y0 = ay;
            if (by < cy) {
                LAST_CORNERS(bx, by, cx, cy);
            } else {
                LAST_CORNERS(cx, cy, bx, by);
            }
        } else {
            x0 = cx;
            y0 = cy;
            LAST_CORNERS(ax, ay, bx, by);
        }
    } else {
        if (by < cy) {
            x0 = bx;
            y0 = by;
            if (ay < cy) {
                LAST_CORNERS(ax, ay, cx, cy);
            } else {
                LAST_CORNERS(cx, cy, ax, ay);
            }
        } else {
            x0 = cx;
            y0 = cy;
            LAST_CORNERS(bx, by, ax, ay);
        }
    }

    full = y2 - y0;
    upper = y1 - y0;
    lower = y2 - y1;
    xmin = REGION_MAX(REGION_MIN(REGION_MIN(ax, bx), cx), 0.0F);
    xmax = REGION_MIN(REGION_MAX(REGION_MAX(ax, bx), cx), width + (-1.0F));
    pixel = ARGB4444_PIXEL(color);

    PAINT_HALF(y0, y1, x0, y0, x1 - x0, upper);
    PAINT_HALF(y1, y2, x2, y2, x2 - x1, lower);
}
