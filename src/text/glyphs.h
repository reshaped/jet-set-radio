#ifndef JGR_GLYPHS_H
#define JGR_GLYPHS_H

#include "text/font.h"
#include "draw/sprites.h"

enum {
    /* the glyphs one draw can build, and the flags of each glyph's sprite */
    GLYPH_CAPACITY = 256,
    GLYPH_SPRITE_FLAGS = 0x2580,
    /* a half-width glyph's sprite priority. a full-width glyph's is 0.
     * draw_sprites adds priority / 32767 to the list's depth */
    GLYPH_HALF_PRIORITY = 100,

    /* the fonts, and the slots set_text_font selects from */
    TEXT_FONT_COUNT = 3,
    TEXT_FONT_SLOT_COUNT = 4,

    /* the bytes of text, which text.h describes. a byte from TEXT_LEAD_MIN
     * starts a two-byte character. under a language other than Japanese, it
     * must also be below TEXT_LATIN_SYMBOL_END */
    TEXT_LEAD_MIN = 0x80,
    TEXT_LATIN_SYMBOL_END = 0xa0,
    TEXT_PAIR_BYTES = 2,
    TEXT_COLOR_ESCAPE_BYTES = 5,
    TEXT_ESCAPE_BYTES = 2,

    /* kana_group's results. KANA_GROUP_HIGH holds the codes from
     * kana_bases[4] up. each other group is named for the Shift-JIS
     * characters it starts with */
    KANA_GROUP_NONE = -1,
    KANA_GROUP_SYMBOLS = 0,
    KANA_GROUP_ALPHANUMERIC = 1,
    KANA_GROUP_HIRAGANA = 2,
    KANA_GROUP_KATAKANA = 3,
    KANA_GROUP_HIGH = 4,
    /* kanji_index's result for a code with no kanji */
    KANJI_INDEX_NONE = 0xffff,

    /* the first code ascii_uv has a cell for */
    ASCII_FIRST_CODE = 0x20,
    /* symbol_cell's row starts, and the bias it subtracts in each row */
    SYMBOL_82_FIRST = 0x8240,
    SYMBOL_83_FIRST = 0x8340,
    SYMBOL_81_INDEX_BIAS = 0x8140,
    SYMBOL_82_INDEX_BIAS = 0x8180,
    SYMBOL_83_INDEX_BIAS = 0x8220
};

/* a two-byte symbol's cell on page 1 of a font for a language other than
 * Japanese. 0x8140 takes cell 0, 0x8240 cell 192 and 0x8340 cell 288, and
 * the codes after each follow it */
static inline int symbol_cell(unsigned short code)
{
    int index;
    if (code < SYMBOL_82_FIRST) {
        index = code - SYMBOL_81_INDEX_BIAS;
    } else if (code < SYMBOL_83_FIRST) {
        index = code - SYMBOL_82_INDEX_BIAS;
    } else {
        index = code - SYMBOL_83_INDEX_BIAS;
    }
    return index;
}

/* each draw builds the sprites of its string's glyphs here, over the last
 * draw's */
extern Sprite glyphs[GLYPH_CAPACITY];
/* kana group g starts at code kana_bases[g]. its codes take the cells from
 * kana_offsets[g] of the group's page, in order. the groups are 0 to 4, so
 * nothing reads the sixth entries */
extern unsigned short kana_bases[6], kana_offsets[6];

/* the color $c[d] selects, given index d - '0'. 1 to 6 each select a color,
 * and 0 or any other index white */
unsigned text_color(unsigned char index);
/* 1 if a draw builds a glyph at x, y, else 0. a draw builds one for x from
 * -24 to 640 and y from -24 to 480 */
int text_visible(float x, float y);
/* the index of code's kanji in the font, or KANJI_INDEX_NONE for a code the
 * kanji table lacks. an index up to 440 is that cell of page 0. one from 442
 * is cell index - 441 of page 1. the table holds no 441, which would lie past
 * page 0's last row */
unsigned short kanji_index(unsigned short code);

/* the group of code: the last whose base is at most code, or KANA_GROUP_NONE
 * below kana_bases[0]. a code's cell can still lie past its page's last */
int kana_group(unsigned short code);
/* each gives a glyph's cell on its page as texture coordinates from 0 to 1.
 * ascii_uv and latin_uv count half-width cells, ascii_uv from the space and
 * latin_uv from byte 0 */
void ascii_uv(unsigned char code, float *u0, float *v0, float *u1, float *v1);
void latin_uv(unsigned char code, float *u0, float *v0, float *u1, float *v1);
void kana_uv(unsigned short code, float *u0, float *v0, float *u1, float *v1);
void symbol_uv(unsigned short code, float *u0, float *v0, float *u1, float *v1);
void kanji_uv(unsigned short index, float *u0, float *v0, float *u1, float *v1);

/* each fills glyph with the sprite of code at x, y. make_ascii, make_kana
 * and make_kanji take a Japanese font's layout, and make_latin and
 * make_symbol another language's. none reads depth, which the draw sets on
 * the whole list */
void make_ascii(Sprite *glyph, int x, int y, float depth, unsigned short code,
                float sx, float sy, unsigned color);
void make_latin(Sprite *glyph, int x, int y, float depth, unsigned short code,
                float sx, float sy, unsigned color);
void make_kana(Sprite *glyph, int x, int y, float depth, unsigned short code,
               float sx, float sy, unsigned color);
void make_symbol(Sprite *glyph, int x, int y, float depth, unsigned short code,
                 float sx, float sy, unsigned color);
/* code must be one the kanji table holds, which make_kanji doesn't check */
void make_kanji(Sprite *glyph, int x, int y, float depth, unsigned short code,
                float sx, float sy, unsigned color);
#ifdef NONMATCHING
/* make_kanji for an index kanji_index has already found */
void make_kanji_by_index(Sprite *glyph, int x, int y, float depth,
                         unsigned short index, float sx, float sy,
                         unsigned color);
#endif

#endif
