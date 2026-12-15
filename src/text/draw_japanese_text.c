#include "text/text_glyph.h"

/* the byte at text, a two-byte character's second. the asm loads it into
 * R0 and then copies it, as the original does */
static inline char second_byte(register const char *text)
{
#ifdef __MWERKS__
    register char value;
    /* clang-format off */
    asm {
        MOV.B @text, R0
        MOV R0, value
    }
    /* clang-format on */
    return value;
#else
    return *text;
#endif
}

/* the first code drawn as a kanji, which kana_bases[4] holds too. the asm
 * keeps the original's MOV.L of it and the EXTU.W after it */
static inline unsigned kanji_code_threshold(void)
{
    enum { start = 0x8890 };
#ifdef __MWERKS__
    register unsigned limit;
    /* clang-format off */
    asm {
        MOV.L start, R0
        EXTU.W R0, R0
        MOV R0, limit
    }
    /* clang-format on */
    return limit;
#else
    return start;
#endif
}

void draw_japanese_text(int x, int start_y, float depth, const char *text,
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
        code = (unsigned char)*text++;
        if (code < TEXT_LEAD_MIN) {
            if (code == '$') {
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
                if (code >= ASCII_FIRST_CODE && count < GLYPH_CAPACITY &&
                    text_visible(cursor, y)) {
                    BUILD_GLYPH(make_ascii, &glyphs[count], cursor, y, depth,
                                code, sx, sy, color);
                    ++count;
                }
                cursor += current_font->width * sx / 2.0F;
            }
        } else {
            unsigned short low;
            int pair;
            if (!*text) {
                break;
            }
            low = second_byte(text++) & 0xff;
            pair = (unsigned short)(code << 8) | low;

            if ((unsigned short)pair >= kanji_code_threshold()) {
                if (count < GLYPH_CAPACITY && text_visible(cursor, y)) {
                    unsigned short index = kanji_index(pair);
                    if (index != KANJI_INDEX_NONE) {
                        make_kanji_by_index(&glyphs[count], cursor, y, depth,
                                            index, sx, sy, color);
                        ++count;
                    }
                }
            } else {
                int group = kana_group(pair);
                if (group != KANA_GROUP_NONE && count < GLYPH_CAPACITY &&
                    text_visible(cursor, y)) {
                    int atlas_index =
                        pair - kana_bases[group] + kana_offsets[group];
                    if (atlas_index >= 0 &&
                        atlas_index <
                            current_font->rows * current_font->columns) {
                        BUILD_GLYPH(make_kana, &glyphs[count], cursor, y, depth,
                                    pair, sx, sy, color);
                        ++count;
                    }
                }
            }
            cursor += current_font->width * sx;
        }
    }
#else
    while (*text) {
        code = *text++;
        if (code < TEXT_LEAD_MIN) {
            if (code == '$') {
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
                    BUILD_GLYPH(make_ascii, &glyphs[count], cursor, y, depth,
                                code, sx, sy, color);
                    ++count;
                }
                cursor += current_font->width * sx / 2.0F;
            }
        } else {
            unsigned short low = second_byte(text++) & 0xff;
            int pair = (unsigned short)(code << 8) | low;

            if ((unsigned short)pair >= kanji_code_threshold()) {
                if (text_visible(cursor, y)) {
                    BUILD_GLYPH(make_kanji, &glyphs[count], cursor, y, depth,
                                pair, sx, sy, color);
                    ++count;
                }
            } else {
                if (text_visible(cursor, y)) {
                    BUILD_GLYPH(make_kana, &glyphs[count], cursor, y, depth,
                                pair, sx, sy, color);
                    ++count;
                }
            }
            cursor += current_font->width * sx;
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
