#include <assert.h>
#include <string.h>
#include "text/glyphs.h"

static Font font = {.width = 24, .height = 18, .rows = 3, .columns = 5};
Font *current_font = &font;
static Sprite sprite;
static unsigned short glyph_index;
static int group, phase;

unsigned short kanji_index(unsigned short code)
{
    assert(phase == 0 && code == 0x8a67);
    ++phase;
    return glyph_index;
}

int kana_group(unsigned short code)
{
    assert(phase == 0 && code == 0x829f);
    ++phase;
    return group;
}

static void set_uv(float *u0, float *v0, float *u1, float *v1)
{
    assert(phase == 1);
    ++phase;
    assert(u0 == &sprite.u0 && v0 == &sprite.v0);
    assert(u1 == &sprite.u1 && v1 == &sprite.v1);
    *u0 = 0.25F;
    *v0 = 0.5F;
    *u1 = 0.75F;
    *v1 = 1;
}

void kanji_uv(unsigned short index, float *u0, float *v0, float *u1, float *v1)
{
    assert(index == glyph_index);
    set_uv(u0, v0, u1, v1);
}

void kana_uv(unsigned short code, float *u0, float *v0, float *u1, float *v1)
{
    assert(code == 0x829f);
    set_uv(u0, v0, u1, v1);
}

static void check(int texture)
{
    int i;
    assert(phase == 2);
    assert(sprite.texture == texture && sprite.flags == GLYPH_SPRITE_FLAGS);
    assert(sprite.x == -11 && sprite.y == 17);
    assert(sprite.width == 36 && sprite.height == 9);
    assert(sprite.angle == 0 && sprite.priority == 0);
    assert(sprite.pivot_x == 0.5F && sprite.pivot_y == 0.5F);
    for (i = 0; i < 4; ++i) {
        assert(sprite.colors[i] == 0x80f04112);
    }
    assert(sprite.u0 == 0.25F && sprite.v0 == 0.5F);
    assert(sprite.u1 == 0.75F && sprite.v1 == 1);
}

int main(void)
{
    /* KANA_GROUP_HIRAGANA and KANA_GROUP_HIGH are on texture 1 */
    for (group = 0; group <= 5; ++group) {
        memset(&sprite, 0xa5, sizeof(sprite));
        phase = 0;
        make_kana(&sprite, -11, 17, 0.25F, 0x829f, 1.5F, 0.5F, 0x80f04112);
        check(group == KANA_GROUP_HIRAGANA || group == KANA_GROUP_HIGH);
    }
    /* a kanji index up to 15 is on texture 0, and 16 is on texture 1. 15 is
     * the font's rows times columns */
    for (glyph_index = 14; glyph_index <= 16; ++glyph_index) {
        memset(&sprite, 0xa5, sizeof(sprite));
        phase = 0;
        make_kanji(&sprite, -11, 17, 0.25F, 0x8a67, 1.5F, 0.5F, 0x80f04112);
        check(glyph_index == 16);
    }
    return 0;
}
