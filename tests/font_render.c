#include <assert.h>
#include <string.h>
#include "game.h"
#include "text/glyphs.h"
#include "text/text.h"
#ifdef DREAMCAST
#include "wide.h"

int wide_draw;
float wide_anchor = WIDE_MIDDLE;
static float anchor, scale;

float port_screen_x(float x)
{
    return wide_draw ? (x - wide_anchor) * WIDE_X + wide_anchor : x;
}
#endif

/* render draws every string in this color and at this depth */
#define TINT 0x80556677
#define DEPTH 0.375F

/* each font's atlas is 512 pixels square, with 21 columns of 24 by 24
 * cells. a half-width glyph takes half a cell, so its rows hold 42 */
#define ATLAS_SIZE 512
#define CELL_SIZE 24
#define COLUMNS 21

int language;
TextureList font_0, font_1, font_2;

static int phase;
static int expected_count;
static TextureList *expected_textures;

void njColorClampMode(int mode)
{
    assert((phase == 0 && mode == 0) || (phase == 2 && mode == 1));
    ++phase;
}

void draw_sprites(TextureList *textures, SpriteList *list)
{
    assert(phase == 1 && textures == expected_textures);
    assert(list->sprites == glyphs && list->count == expected_count);
    assert(list->x == 0 && list->y == 0 && list->depth == DEPTH);
    assert(list->angle == 0 && list->scale_x == 1 && list->scale_y == 1);
#ifdef DREAMCAST
    if (!wide_draw || scale != 1) {
        assert(wide_anchor == anchor);
    } else {
        for (int i = 0; i < expected_count; ++i) {
            Sprite *glyph = &glyphs[i];
            float left = port_screen_x(glyph->x);
            float right = port_screen_x(glyph->x + glyph->width);
            float delta = left - ((glyph->x - anchor) * WIDE_X + anchor);
            assert(left == (int)left && right == (int)right);
            assert(right - left == glyph->width * WIDE_X);
            assert(delta >= -0.5F && delta <= 0.5F);
        }
    }
#endif
    ++phase;
}

static void render(int lang, int x, int y, const char *text, float sx, float sy,
                   int count)
{
    memset(glyphs, 0xa5, sizeof(glyphs));
    language = lang;
    phase = 0;
    expected_count = count;
#ifdef DREAMCAST
    anchor = wide_anchor;
    scale = sx;
#endif
    draw_font_text(x, y, DEPTH, text, TINT, sx, sy);
#ifdef DREAMCAST
    assert(wide_anchor == anchor);
#endif
    assert(phase == 3);
    if (count < GLYPH_CAPACITY) {
        Sprite untouched;
        memset(&untouched, 0xa5, sizeof(untouched));
        assert(memcmp(&glyphs[count], &untouched, sizeof(untouched)) == 0);
    }
}

/* check that glyphs[slot] draws cell index of the given texture. it must sit
 * at x and y and span width by height pixels */
static void check(int slot, int x, int y, float width, float height,
                  unsigned color, int texture, int half_width, int index)
{
    Sprite *glyph = &glyphs[slot];
    int cell_width = half_width ? 12 : CELL_SIZE;
    int columns = half_width ? 42 : COLUMNS;
    int u = index % columns * cell_width;
    int v = index / columns * CELL_SIZE;
    int i;

    assert(glyph->texture == texture && glyph->flags == GLYPH_SPRITE_FLAGS);
    assert(glyph->x == x && glyph->y == y);
    assert(glyph->width == width && glyph->height == height);
    assert(glyph->angle == 0 &&
           glyph->priority == (half_width ? GLYPH_HALF_PRIORITY : 0));
    assert(glyph->pivot_x == 0.5F && glyph->pivot_y == 0.5F);
    for (i = 0; i < 4; ++i) {
        assert(glyph->colors[i] == color);
    }
    assert(glyph->u0 * ATLAS_SIZE == u &&
           glyph->u1 * ATLAS_SIZE == u + cell_width);
    assert(glyph->v0 * ATLAS_SIZE == v &&
           glyph->v1 * ATLAS_SIZE == v + CELL_SIZE);
}

int main(void)
{
    int i;
    char full[GLYPH_CAPACITY + 1];

    assert(sizeof(Sprite) == 64 && sizeof(glyphs) == 0x4000);
    set_text_font(TEXT_FONT_MAIN);
    expected_textures = &font_0;
    render(0, 13, 5, "A$c[3]\x81\x40\x82\x9f$n\x8a\x67$m\x89\x69", 1.5F, 0.5F,
           5);
    check(0, 13, 5, 18, 12, TINT, 1, 1, 'A' - 32);
    check(1, 31, 5, 36, 12, 0xff00ff00, 0, 0, 0);
    check(2, 67, 5, 36, 12, 0xff00ff00, 1, 0, 62);
    check(3, 13, 17, 36, 12, 0xff00ff00, 0, 0, 0);
    check(4, 13, 33, 36, 12, 0xff00ff00, 1, 0, 1);

    set_text_font(TEXT_FONT_BASIC);
    expected_textures = &font_1;
    render(1, 7, 8, "A\x81\x40$c[2]\x82\x40$n\x83\x40$m\xa0", 1, 1, 5);
    check(0, 7, 8, 12, 24, TINT, 0, 1, 'A');
    check(1, 19, 8, 24, 24, TINT, 1, 0, 0);
    check(2, 43, 8, 24, 24, 0xffc80000, 1, 0, 192);
    check(3, 7, 32, 24, 24, 0xffc80000, 1, 0, 288);
    check(4, 7, 64, 12, 24, 0xffc80000, 0, 1, 0xa0);

    /* a glyph is drawn only at x from -24 to 640 and y from -24 to 480. one
     * outside still moves the cursor but takes no slot */
    set_text_font(TEXT_FONT_SIMPLE);
    expected_textures = &font_2;
    for (i = 0; i < LANGUAGE_COUNT; ++i) {
        render(i, 0, 0, "", 1, 1, 0);
        render(i, -36, -24, "AB", 1, 1, 1);
        check(0, -24, -24, 12, 24, TINT, i == 0, 1, i == 0 ? 'B' - 32 : 'B');
        render(i, 640, 480, "AB", 1, 1, 1);
        render(i, 640, 481, "A", 1, 1, 0);
        render(i, 0, -25, "A", 1, 1, 0);
    }

    memset(full, 'A', GLYPH_CAPACITY);
    full[GLYPH_CAPACITY] = 0;
    render(1, 0, 0, full, 0.125F, 1, GLYPH_CAPACITY);
    for (i = 0; i < GLYPH_CAPACITY; ++i) {
        check(i, i, 0, 1.5F, 24, TINT, 0, 1, 'A');
    }
#ifdef DREAMCAST
    const float anchors[] = {WIDE_LEFT, WIDE_MIDDLE, WIDE_RIGHT};
    wide_draw = 1;
    for (int lang = 0; lang < 2; ++lang) {
        for (int a = 0; a < 3; ++a) {
            wide_anchor = anchors[a];
            for (int x = -13; x <= 13; ++x) {
                render(lang, x, 8, "A\x81\x40$nB", 1, 1, 3);
                check(0, x, 8, 12, 24, TINT, !lang, 1, lang ? 'A' : 'A' - 32);
                check(1, x + 12, 8, 24, 24, TINT, lang, 0, 0);
                render(lang, x, 8, "AB", 1.5F, 1, 2);
            }
        }
    }
#endif
    return 0;
}
