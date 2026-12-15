#include "text/glyph_uv.h"

void make_latin(Sprite *glyph, int x, int y, float depth, unsigned short code,
                float sx, float sy, unsigned color)
{
    glyph->texture = 0;
    set_half_width_glyph(glyph, x, y, sx, sy, color);
    set_latin_uv(glyph, code);
}
