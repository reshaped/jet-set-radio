#include "draw/texture_paint.h"

void fill_texture_rectangle(TextureList *list, unsigned index, float x0,
                            float y0, float x1, float y1, unsigned color,
                            unsigned pattern)
{
    TextureInfo *info = TEXTURE_AT(list->textures, index)->filename;
    unsigned width = TEXINFO_WIDTH(info);
    unsigned height = TEXINFO_HEIGHT(info);
    unsigned short *pixels = TEXINFO_PIXELS(info);
    unsigned left, top, right, bottom;
    unsigned pixel;
    unsigned x, y;

    left = REGION_CLIP(REGION_MIN(x0, x1), width);
    top = REGION_CLIP(REGION_MIN(y0, y1), height);
    right = REGION_CLIP(REGION_MAX(x0, x1), width);
    bottom = REGION_CLIP(REGION_MAX(y0, y1), height);
    pixel = ARGB4444_PIXEL(color);
    for (y = top; y < bottom; ++y) {
        unsigned pos = left + y * width;
        unsigned row_bit_offset = (y & 3) * 4;
        for (x = left; x < right; ++x) {
            if (pattern & PATTERN_BIT(x, row_bit_offset)) {
                pixels[pos] = pixel;
            }
            ++pos;
        }
    }
}
