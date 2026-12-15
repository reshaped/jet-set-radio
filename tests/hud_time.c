/* draw_time_digits draws a time right to left: hundredths, tenths, the
 * point, then the whole seconds. the port rounds to the nearest hundredth */
#include "timing.h"
#include "hud/digits.h"
#include "hud/meter_assets.h"
#include <assert.h>

/* the time bank holds glyphs 0 to 9 for the digits, then the point */
#define GLYPHS 11
#define POINT_GLYPH 10

TextureList game_01_set_000;
static SpriteList lists[GLYPHS];
static SpriteList *slots[GLYPHS];
static SpriteSlot bank[GLYPHS];
SpriteSlot *digit_sprites[] = {0, 0, bank, 0};
SpriteSlot *separator_sprites[4];
static int count, drawn[12];

void position_sprites(SpriteList *list, float x, float y, float depth)
{
}
void scale_sprites(SpriteList *list, float x, float y)
{
}

void draw_sprites(TextureList *textures, SpriteList *list)
{
    assert(count < 12);
    drawn[count++] = list - lists;
}

int main(void)
{
    Sprite sprite = {0};
    for (int i = 0; i < GLYPHS; i++) {
        lists[i].sprites = &sprite;
        slots[i] = &lists[i];
        bank[i] = &slots[i];
    }
    for (int tick = 0; tick <= 60 * GAME_TICKS_PER_SECOND; ++tick) {
        int rate = GAME_TICKS_PER_SECOND;
        int whole = tick / rate;
        int hundredths = ((tick % rate) * 100 + rate / 2) / rate;

        count = 0;
        draw_time_digits(0, 0, -1, tick, 1, DIGITS_TIME);
        assert(count == (whole < 10 ? 4 : 5));
        assert(drawn[0] == hundredths % 10 && drawn[1] == hundredths / 10);
        assert(drawn[2] == POINT_GLYPH && drawn[3] == whole % 10);
        if (whole >= 10) {
            assert(drawn[4] == whole / 10);
        }
    }
    return 0;
}
