#include "draw/texture_region.h"

/* load a part of the source at pixels into texture index of the current
 * list. pixels is a file's name unless attributes holds TEXTURE_MEMORY.
 * rectangle is seven words. the first two are the part's width and height.
 * then come its x and y in the texture, and its x and y in the source. the
 * last is the length of the source's rows, in pixels. it returns 1, or -1
 * where it fails. a width or height of 0 or over 1024 fails */
int njReLoadRectangleTexturePartNum(unsigned index, void *pixels,
                                    unsigned attributes, unsigned *rectangle);

void upload_texture_region(TextureList *list, unsigned index, float x0,
                           float y0, float x1, float y1)
{
    TextureInfo *info = TEXTURE_AT(list->textures, index)->filename;
    unsigned width = TEXINFO_WIDTH(info);
    unsigned height = TEXINFO_HEIGHT(info);
    unsigned short *pixels = TEXINFO_PIXELS(info);
    unsigned left, top, right, bottom;
    unsigned rect[7];

    left = REGION_LOW(x0, x1, width);
    top = REGION_LOW(y0, y1, height);
    right = REGION_HIGH(x0, x1, width);
    bottom = REGION_HIGH(y0, y1, height);

    rect[0] = right - left;
    rect[1] = bottom - top;
    rect[2] = left;
    rect[3] = top;
    rect[4] = left;
    rect[5] = top;
    rect[6] = width;
    njSetTexture(list);
    njReLoadRectangleTexturePartNum(index, pixels, TEXTURE_MEMORY, rect);
}
