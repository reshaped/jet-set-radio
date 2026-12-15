#include "text/glyphs.h"

unsigned short kana_bases[6] = {0x8140, 0x8240, 0x829f, 0x8340, 0x8890};
unsigned short kana_offsets[6] = {0, 189, 62, 285, 159};

typedef struct {
    unsigned short code, index;
} Kanji;

static Kanji kanji[] = {
#include "text/kanji.inc"
};

#define KANJI_COUNT ((int)(sizeof kanji / sizeof kanji[0]))
#define TEXT_VISIBLE_MIN (-24)
#define SCREEN_WIDTH 640
#define SCREEN_HEIGHT 480

int kana_group(unsigned short code)
{
    if (code < kana_bases[0]) {
        return KANA_GROUP_NONE;
    }
    if (code < kana_bases[1]) {
        return KANA_GROUP_SYMBOLS;
    }
    if (code < kana_bases[2]) {
        return KANA_GROUP_ALPHANUMERIC;
    }
    if (code < kana_bases[3]) {
        return KANA_GROUP_HIRAGANA;
    }
    if (code < kana_bases[4]) {
        return KANA_GROUP_KATAKANA;
    }
    return KANA_GROUP_HIGH;
}

unsigned text_color(unsigned char index)
{
    switch (index) {
    case 0:
        return 0xffffffff;
    case 1:
        return 0xff000000;
    case 2:
        return 0xffc80000;
    case 3:
        return 0xff00ff00;
    case 4:
        return 0xff4040ff;
    case 5:
        return 0xffffff00;
    case 6:
        return 0xffff2e00;
    default:
        return 0xffffffff;
    }
}

unsigned short kanji_index(unsigned short code)
{
    int i;
    for (i = 0; i < KANJI_COUNT; ++i) {
        if (kanji[i].code == code) {
            return kanji[i].index;
        }
    }
    return KANJI_INDEX_NONE;
}

int text_visible(float x, float y)
{
    if (x < TEXT_VISIBLE_MIN || x > SCREEN_WIDTH || y < TEXT_VISIBLE_MIN ||
        y > SCREEN_HEIGHT) {
        return 0;
    }
    return 1;
}
