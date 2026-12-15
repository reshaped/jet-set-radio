#include <assert.h>
#include <limits.h>
#include <ninja.h>
#include <string.h>
#include "readout.h"
#include "../sdk/ninja/debugvq.h"

static int lines, bands;
static char text[12][33];
static unsigned tint;
static NJS_POINT2 top, bottom;

void njDrawPolygon2D(NJS_POINT2COL *p, Int n, Float z, Uint32 flags)
{
    assert(n == 4 && p->num == 4 && !p->tex && z == -1);
    assert(flags == (NJD_FILL | NJD_TRANSPARENT));
    top = p->p[0];
    bottom = p->p[2];
    assert(top.x >= 32 && top.y >= 100);
    assert(bottom.x <= 608 && bottom.y <= 448);
    assert(p->col[0].color == 0xa0000000);
    ++bands;
}

void readout_print(int x, int y, const char *s, unsigned color)
{
    assert(lines < 12 && strlen(s) <= 32);
    assert(x > top.x && x + strlen(s) * READOUT_ADVANCE < bottom.x);
    assert(y > top.y && y + READOUT_HEIGHT < bottom.y);
    if (!lines) {
        tint = color;
    }
    strcpy(text[lines++], s);
}

static void draw(int page, const char *note, const ReadoutSample *sample)
{
    lines = bands = 0;
    readout_draw(page, note, sample);
}

/* a glyph names a codebook entry for each of its 16 squares of 2 by 2
 * texels. readout_font writes SQUARE_PATTERNS entries from
 * READOUT_FIRST_ENTRY, one for each pattern of white texels */
#define SQUARE_PATTERNS 16

static void font_test(void)
{
    struct nj_debug_texture atlas;
    memset(&atlas, 0xaa, sizeof atlas);
    readout_font(&atlas);
    /* bit x of rows[y] is set where texel (x, y) of 'F' is white */
    const unsigned rows[8] = {31, 1, 1, 15, 1, 1, 1, 0};
    /* glyphs, a glyph's squares and a square's texels all run in twiddled
     * order. a twiddled index interleaves the bits of y and x, each y bit
     * below its x bit. 'F' | 0x80, at row 12 and column 6 of the 16 by 16
     * glyphs, is glyph 0x78. the loop checks all 64 texels, so the clear last
     * row and columns 5 to 7 count too */
    for (unsigned y = 0; y < 8; ++y) {
        for (unsigned x = 0; x < 8; ++x) {
            unsigned square = (y & 2) / 2 + (x & 2) + (y & 4) + (x & 4) * 2;
            unsigned entry = atlas.glyphs[0x78][square];
            unsigned color = atlas.codebook[entry][(x & 1) * 2 + (y & 1)];
            assert(color == (rows[y] & (1 << x) ? 0xffff : 0));
        }
    }
    /* readout_print draws character c with the glyph for c | 0x80. each
     * character in chars needs that glyph, built only from the
     * SQUARE_PATTERNS entries and not all clear */
    const char *chars = "()+-./0123456789:ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    for (; *chars; ++chars) {
        unsigned glyph = 0;
        for (unsigned i = 0; i < 4; ++i) {
            unsigned char code = *chars | 0x80;
            glyph |= ((code >> i & 1) * 2 + (code >> (i + 4) & 1)) << (2 * i);
        }
        int ink = 0;
        for (int i = 0; i < 16; ++i) {
            unsigned entry = atlas.glyphs[glyph][i];
            assert(entry >= READOUT_FIRST_ENTRY &&
                   entry < READOUT_FIRST_ENTRY + SQUARE_PATTERNS);
            ink |= entry != READOUT_FIRST_ENTRY;
        }
        assert(ink);
    }
    /* plain 'F', glyph 0x38, and codebook entry 53 keep the 0xaa fill */
    assert(atlas.codebook[53][3] == 0xaaaa && atlas.glyphs[0x38][0] == 0xaa);
}

int main(void)
{
    font_test();
#ifdef JGR_PAL50
    assert(BLANK_COUNTS == 15625 && !strcmp(ADAPTIVE_FPS, "50 FPS") &&
           !strcmp(FIXED_FPS, "25 FPS"));
#else
    assert(BLANK_COUNTS == 13034 && !strcmp(ADAPTIVE_FPS, "60 FPS") &&
           !strcmp(FIXED_FPS, "30 FPS"));
#endif
    ReadoutSample s = {.fps = 30,
                       .tick_rate = 30,
                       .ticks = 15,
                       .wide = 1,
                       .smooth = 1,
                       .hold = "RENDER",
                       .hold_ticks = 12,
                       .update = {781, 1563},
                       .render = {BLANK_COUNTS, BLANK_COUNTS + 1}};

    draw(READOUT_OFF, NULL, NULL);
    assert(!lines && !bands);
    draw(READOUT_OFF, "16:9 ON", NULL);
    assert(lines == 1 && bands == 1 && !strcmp(text[0], "16:9 ON"));
    draw(READOUT_FPS, NULL, NULL);
    assert(lines == 1 && !strcmp(text[0], "-- FPS"));
    draw(READOUT_FPS, NULL, &s);
    assert(lines == 1 && bands == 1 && !strcmp(text[0], "30 FPS"));
    assert(top.y == 104 && bottom.x == 606 && bottom.y == 128);

    draw(READOUT_TIMES, ADAPTIVE_FPS " ON", &s);
    assert(lines == 12 && bands == 2 && tint == 0xffff5050);
    assert(!strcmp(text[1], "16:9  " ADAPTIVE_FPS " HELD"));
    assert(strstr(text[2], "RENDER  12 TICKS"));
    assert(strstr(text[3], "SPLIT 0/15") && strstr(text[5], "1.0   2.0"));
    s.splits = 14;
    draw(READOUT_TIMES, NULL, &s);
    assert(strstr(text[1], "MIXED") && strstr(text[3], "SPLIT 14/15"));
    s.splits = 15;
    s.hold = NULL;
    s.render.peak = BLANK_COUNTS;
    draw(READOUT_TIMES, NULL, &s);
    assert(tint == 0xffff5050);
    s.render.peak = BLANK_COUNTS - 1;
    draw(READOUT_TIMES, NULL, &s);
    assert(lines == 10 && tint == 0xffffc040 && strstr(text[1], "ON"));
    s.smooth = 0;
    s.wide = 0;
    draw(READOUT_TIMES, NULL, &s);
    assert(tint == 0xff60e080 && !strcmp(text[1], "4:3  " ADAPTIVE_FPS " OFF"));

    s.update_cache = (ReadoutCache){1024, 2048, 17, 3, 200000, 50000};
    draw(READOUT_CACHE, NULL, &s);
    assert(lines == 8 && strstr(text[2], "2048") && strstr(text[2], "--"));
    s.draw_cache = (ReadoutCache){2048, 4096, 42, 0, 400000, 70000};
    draw(READOUT_CACHE, NULL, &s);
    assert(strstr(text[4], "17") && strstr(text[4], "42"));
    assert(strstr(text[6], "1.0 MS") && strstr(text[6], "2.0 MS"));

    s.draws[0] = (ReadoutTask){0x8c123456, 781, "PLAYER"};
    s.steps[0] = (ReadoutTask){0, 1563, NULL};
    s.lists = (ReadoutLists){256, 512, 128, 1024};
    s.peak_lists = (ReadoutLists){512, 1024, 256, 1280};
    draw(READOUT_TASKS, NULL, &s);
    assert(lines == 6 && strstr(text[1], "PLAYER 8C123456"));
    assert(strstr(text[2], "OTHER") && strstr(text[2], "2.0"));
    assert(!strcmp(text[4], " AVG    1    2    1    4"));
    assert(!strcmp(text[5], "PEAK    2    4    1    5"));

    s.fps = s.ticks = s.splits = s.late = s.hold_ticks = UINT_MAX;
    s.smooth = 1;
    s.wait.peak = UINT_MAX;
    s.hold = "A LONG REASON THAT EXCEEDS THE AVAILABLE SPACE";
    draw(READOUT_TIMES, s.hold, &s);
    assert(lines == 12 && strstr(text[10], "999.9"));
    return 0;
}
