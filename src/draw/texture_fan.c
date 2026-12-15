#include "draw/texture_paint.h"

void fill_texture_fan(TextureList *list, unsigned index, SpritePoint *points,
                      unsigned count, unsigned color, unsigned pattern)
{
    unsigned triangles, i;
    if (!count) {
        return;
    }
    if (count == 1) {
        return;
    }
    if (count == 2) {
        return;
    }
    triangles = count - 2;
    for (i = 0; i < triangles; ++i) {
        fill_texture_triangle(list, index, points[0].x, points[0].y,
                              points[i + 1].x, points[i + 1].y, points[i + 2].x,
                              points[i + 2].y, color, pattern);
    }
}
