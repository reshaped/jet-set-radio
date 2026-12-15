#include "text/glyph_uv.h"

void make_ascii(Sprite *glyph, int x, int y, float depth, unsigned short code,
                float sx, float sy, unsigned color)
{
    glyph->texture = 1;
    set_half_width_glyph(glyph, x, y, sx, sy, color);
    set_ascii_uv(glyph, code);
}
