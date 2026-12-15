#include "text/glyph_uv.h"

void make_symbol(Sprite *glyph, int x, int y, float depth, unsigned short code,
                 float sx, float sy, unsigned color)
{
    glyph->texture = 1;
    glyph->flags = GLYPH_SPRITE_FLAGS;
    glyph->x = x;
    glyph->y = y;
    glyph->width = current_font->width * sx;
    glyph->height = current_font->height * sy;
    glyph->angle = 0;
    glyph->priority = 0;
    glyph->pivot_x = glyph->pivot_y = 0.5F;
    glyph->colors[0] = color;
    glyph->colors[1] = color;
    glyph->colors[2] = color;
    glyph->colors[3] = color;
    set_symbol_uv(glyph, code);
}
