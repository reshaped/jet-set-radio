#include "text/full_width_glyph.h"

void make_kana(Sprite *glyph, int x, int y, float depth, unsigned short code,
               float sx, float sy, unsigned color)
{
    int group = kana_group(code);
    if (group == KANA_GROUP_HIRAGANA || group == KANA_GROUP_HIGH) {
        glyph->texture = 1;
    } else {
        glyph->texture = 0;
    }
    set_full_width_glyph(glyph, x, y, sx, sy, color);
    kana_uv(code, &glyph->u0, &glyph->v0, &glyph->u1, glyph_v1(glyph));
}
