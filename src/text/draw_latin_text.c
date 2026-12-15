#include "text/text_glyph.h"

void draw_latin_text(int x, int start_y, float depth, const char *text,
                     unsigned tint, float sx, float sy)
{
    SpriteList list;
    int count;
    unsigned color;
    unsigned short code;
    int cursor;
    int y;

#ifdef NONMATCHING
    if (!current_font) {
        return;
    }
#endif

    color = tint;
    cursor = x;
    y = start_y;
    count = 0;

#ifdef NONMATCHING
    while (text && *text) {
        code = *text++ & 0xff;
        if (code >= TEXT_LEAD_MIN && code < TEXT_LATIN_SYMBOL_END) {
            int symbol_index;
            if (!*text) {
                break;
            }
            code = (code << 8) | (*text++ & 0xff);
            symbol_index = symbol_cell(code);
            if (symbol_index >= 0 &&
                symbol_index < current_font->rows * current_font->columns &&
                count < GLYPH_CAPACITY && text_visible(cursor, y)) {
                BUILD_GLYPH(make_symbol, &glyphs[count], cursor, y, depth, code,
                            sx, sy, color);
                ++count;
            }
            cursor += current_font->width * sx;
        } else if (code == '$') {
            if (!*text) {
                break;
            }
            switch ((unsigned char)*text++) {
            case 'c':
                if (!text[0] || !text[1] || !text[2]) {
                    text = 0;
                    break;
                }
                ++text;
                color = text_color(color_digit(*text++));
                ++text;
                break;
            case 'n':
                y += current_font->height * sy;
                cursor = x;
                break;
            case 'm':
                y += current_font->height * 4.0F / 3.0F * sy;
                cursor = x;
                break;
            }
        } else {
            if (count < GLYPH_CAPACITY && text_visible(cursor, y)) {
                BUILD_GLYPH(make_latin, &glyphs[count], cursor, y, depth, code,
                            sx, sy, color);
                ++count;
            }
            cursor += current_font->width * sx / 2.0F;
        }
    }
#else
    while (*text) {
        code = *text++ & 0xff;
        if (code >= TEXT_LEAD_MIN && code < TEXT_LATIN_SYMBOL_END) {
            code = (code << 8) | (*text++ & 0xff);
            if (text_visible(cursor, y)) {
                BUILD_GLYPH(make_symbol, &glyphs[count], cursor, y, depth, code,
                            sx, sy, color);
                ++count;
            }
            cursor += current_font->width * sx;
        } else if (code == '$') {
            switch ((unsigned char)*text++) {
            case 'c':
                ++text;
                color = text_color(color_digit(*text++));
                ++text;
                break;
            case 'n':
                y += current_font->height * sy;
                cursor = x;
                break;
            case 'm':
                y += current_font->height * 4.0F / 3.0F * sy;
                cursor = x;
                break;
            }
        } else {
            if (text_visible(cursor, y)) {
                BUILD_GLYPH(make_latin, &glyphs[count], cursor, y, depth, code,
                            sx, sy, color);
                ++count;
            }
            cursor += current_font->width * sx / 2.0F;
        }
    }
#endif

    list.sprites = glyphs;
    list.count = count;
    list.x = list.y = 0;
    list.depth = depth;
    list.angle = 0;
    list.scale_x = list.scale_y = 1;
    njColorClampMode(0);
    draw_sprites(current_font->textures, &list);
    njColorClampMode(1);
}
