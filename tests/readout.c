#include <assert.h>
#include <limits.h>
#include <ninja.h>
#include <string.h>
#include "readout.h"
#include "route.h"
#include "shine_stage.h"

static int lines, bands;
static char text[15][33];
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
    assert(lines < 15 && strlen(s) <= 32);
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
    if (sample && page >= READOUT_TIMES) {
#if defined(SHINE_SCENERY) && !SHINE_SCENERY
        assert(strstr(text[0], "BASELINE"));
#else
        assert(strstr(text[0],
                      sample->scenery_paths & SHNW_DRAWN ? "SHNW" : "SHINE"));
#endif
    }
}

#if !defined(SHINE_SCENERY) || SHINE_SCENERY
static void route_test(void)
{
    RouteSample route = {.ticks = 300,
                         .splits = 295,
                         .blanks = 600,
                         .shown = 595,
                         .slowest_tick = 2,
                         .mid_gaps = 1,
                         .final_gaps = 2,
                         .mid_render = {1563, 2344},
                         .final_render = {2344, 3125},
                         .fps = 59,
                         .wide = 1,
                         .smooth = 1,
                         .update = {781, 1563},
                         .busy = {1563, 2344},
                         .ta = {2344, 3125},
                         .render = {3125, 3906},
                         .midpoint = {3906, 4688},
                         .final = {4688, UINT_MAX}};
    lines = bands = 0;
    readout_route(&route);
    assert(bands == 1 && lines == 15);
    assert(top.x + bottom.x == 640 && top.y + bottom.y == 480);
    assert(!strcmp(text[0], "LIVE ROUTE  SHINE 16:9  ADAPTIVE"));
    assert(!strcmp(text[1], "SHOWN 595/600 VBLANKS  59 FPS"));
    assert(!strcmp(text[2], "SPLIT 295/300 TICKS"));
    assert(!strcmp(text[3], "WORST TICK 2 VBLANKS"));
    assert(!strcmp(text[4], "GAPS  MID 1  FINAL 2"));
    assert(!strcmp(text[5], "MS              AVG   PEAK"));
    assert(!strcmp(text[6], "UPDATE          1.0    2.0"));
    assert(!strcmp(text[7], "BUSY            2.0    3.0"));
    assert(!strcmp(text[8], "TA              3.0    4.0"));
    assert(!strcmp(text[9], "RENDER          4.0    5.0"));
    assert(!strcmp(text[10], "MID BUSY        5.0    6.0"));
    assert(!strcmp(text[11], "FINAL BUSY      6.0  999.9"));
    assert(!strcmp(text[12], "MID GPU         2.0    3.0"));
    assert(!strcmp(text[13], "FINAL GPU       3.0    4.0"));
    assert(!strcmp(text[14], "L+R+UP DETAILS   L+R+X RETURN"));

    route.details = 1;
    route.gpu_over = 2;
    route.busy_over = 11;
    route.dma = (ReadoutTime){781, 1563};
    route.dma_bytes = 256 * 1024;
    route.p95 = (PictureCost){.cpu = 1563, .ta = 2344, .render = UINT_MAX};
    route.mid_p95 = (PictureCost){.cpu = 781, .ta = 1563, .render = 2344};
    route.final_p95 = (PictureCost){.cpu = 3125, .ta = 3906, .render = 4688};
    route.first_single = 34;
    route.first_gap = (RouteTick){7, 2, 1, route.mid_p95, route.final_p95};
    route.worst_pair = (RouteTick){95, 1, UINT_MAX, route.p95, route.mid_p95};
    lines = bands = 0;
    readout_route(&route);
    assert(bands == 1 && lines == 15);
    assert(top.x + bottom.x == 640 && top.y + bottom.y == 480);
    assert(!strcmp(text[0], "P95 MS           CPU    TA   GPU"));
    assert(!strcmp(text[1], "ALL PICTURES     2.0   3.0 999.9"));
    assert(!strcmp(text[2], "MID              1.0   2.0   3.0"));
    assert(!strcmp(text[3], "FINAL            4.0   5.0   6.0"));
    assert(!strcmp(text[4], "FIRST SINGLE  TICK 34"));
    assert(!strcmp(text[5], "FIRST GAP  TICK 7"));
    assert(!strcmp(text[6], "MID 2V           1.0   2.0   3.0"));
    assert(!strcmp(text[7], "FINAL 1V         4.0   5.0   6.0"));
    assert(!strcmp(text[8], "WORST PAIR  TICK 95"));
    assert(!strcmp(text[9], "MID 1V           2.0   3.0 999.9"));
    assert(!strcmp(text[10], "FINAL 9999V      1.0   2.0   3.0"));
    assert(!strcmp(text[11], "OVER 1V  GPU   2  BUSY  11"));
    assert(!strcmp(text[12], "DMA MS  AVG   1.0  PEAK   2.0"));
    assert(!strcmp(text[13], "DMA KIB  AVG  256"));
    assert(!strcmp(text[14], "L+R+UP SUMMARY   L+R+X RETURN"));

    route.details = 0;
    route.wide = route.smooth = route.splits = 0;
    route.shown = route.blanks = route.fps = route.slowest_tick = UINT_MAX;
    lines = bands = 0;
    readout_route(&route);
    assert(bands == 1 && lines == 10);
    assert(top.x + bottom.x == 640 && top.y + bottom.y == 480);
    assert(!strcmp(text[0], "LIVE ROUTE  SHINE 4:3  FIXED"));
    assert(!strcmp(text[1], "SHOWN 9999/9999 VBLANKS  99 FPS"));
    assert(!strcmp(text[2], "SPLIT 0/300 TICKS"));
    assert(!strcmp(text[9], "L+R+UP DETAILS   L+R+X RETURN"));
    route.details = 1;
    route.first_gap =
        (RouteTick){.tick = 99, .final_blanks = 3, .final = route.p95};
    lines = bands = 0;
    readout_route(&route);
    assert(bands == 1 && lines == 8);
    assert(!strcmp(text[2], "FIRST GAP  TICK 99"));
    assert(!strcmp(text[3], "SINGLE 3V        2.0   3.0 999.9"));
    route.first_gap = (RouteTick){0};
    lines = bands = 0;
    readout_route(&route);
    assert(bands == 1 && lines == 7);
    assert(!strcmp(text[2], "NO DISPLAY GAPS"));
}
#endif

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
    /* Both forms of F use the same VQ glyph. Unused codebook entry 53 keeps
     * its 0xaa fill. */
    assert(atlas.codebook[53][3] == 0xaaaa &&
           atlas.glyphs[0x38][0] == atlas.glyphs[0x78][0]);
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
                       .other_cpu = {391, 781},
                       .cpu = {2344, 3125},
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
#if !defined(SHINE_SCENERY) || SHINE_SCENERY
    route_test();
    draw(READOUT_FPS, NULL, &s);
    assert(lines == 1 && !strcmp(text[0], "30 FPS"));
#endif

    draw(READOUT_TIMES, ADAPTIVE_FPS " ON", &s);
    assert(lines == 14 && bands == 2 && tint == 0xffff5050);
    assert(!strcmp(text[1], "16:9  " ADAPTIVE_FPS " HELD"));
    assert(strstr(text[2], "RENDER  12 TICKS"));
    assert(strstr(text[3], "SPLIT 0/15") && strstr(text[5], "1.0   2.0"));
    assert(!strcmp(text[7], "OTHER CPU   0.5   1.0"));
    assert(!strcmp(text[8], "   CPU   3.0   4.0"));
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
    assert(lines == 12 && tint == 0xffffc040 && strstr(text[1], "ON"));
    s.smooth = 0;
    s.wide = 0;
    draw(READOUT_TIMES, NULL, &s);
    assert(tint == 0xff60e080 && !strcmp(text[1], "4:3  " ADAPTIVE_FPS " OFF"));

    s.update_cache = (ReadoutCache){1024, 2048, 17, 3, 200000, 50000};
    draw(READOUT_CACHE, NULL, &s);
    assert(strstr(text[2], "2048") && strstr(text[2], "--"));
    s.draw_cache = (ReadoutCache){2048, 4096, 42, 0, 400000, 70000};
    draw(READOUT_CACHE, NULL, &s);
    assert(strstr(text[4], "17") && strstr(text[4], "42"));
    assert(strstr(text[6], "1.0 MS") && strstr(text[6], "2.0 MS"));
#if defined(SHINE_SCENERY) && !SHINE_SCENERY
    assert(lines == 8);
#else
    assert(lines == 8);
    s.scenery_paths = SHNW_DRAWN;
    s.world_drawn = 42;
    s.world_tested = 128;
    s.world_positions = 3456;
    s.world_packets = 5120;
    draw(READOUT_CACHE, NULL, &s);
    assert(lines == 10);
    assert(!strcmp(text[8], "SHNW BLOCKS    42 /   128"));
    assert(!strcmp(text[9], "POS   3456 PACKETS   5120"));
    s.scenery_paths = 0;
#endif

    s.draws[0] = (ReadoutTask){0x8c123456, 781, "PLAYER"};
    s.steps[0] = (ReadoutTask){0, 1563, NULL};
    s.lists = (ReadoutLists){256, 512, 128, 1024, 512};
    s.peak_lists = (ReadoutLists){512, 1024, 256, 1280, 768};
    draw(READOUT_TASKS, NULL, &s);
    assert(lines == 6 && strstr(text[1], "PLAYER 8C123456"));
    assert(strstr(text[2], "OTHER") && strstr(text[2], "2.0"));
    assert(!strcmp(text[4], " AVG    1    2    1    4    2"));
    assert(!strcmp(text[5], "PEAK    2    4    1    5    3"));
    s.shared_words = 256 * 42;
    s.shadow_tiles = 196;
    s.saved_words = 256 * 18;
    draw(READOUT_TASKS, NULL, &s);
    assert(lines == 8 && !strcmp(text[6], "SHARED OM+TM   42 KIB"));
    assert(!strcmp(text[7], "TM SKIP 196/300 TILES  18 KIB"));
    s.shadow_faces = 133;
    draw(READOUT_TASKS, NULL, &s);
    assert(lines == 9 && !strcmp(text[8], "SHADOW SKIP    133 FACES"));

    draw(READOUT_PHASES, NULL, &s);
    assert(lines == 2 && !strcmp(text[1], "NO SAMPLES"));
    s.phases = (ReadoutPhases){.sampled = 5,
                               .pictures = 15,
                               .project = {781, 1563},
                               .other_draw = {1563, 2344},
                               .draw = {2344, 3125},
                               .cpu = {3906, 4688},
                               .render = {5469, UINT_MAX},
                               .prepare = {78, 156}};
    draw(READOUT_PHASES, "16:9 ON", &s);
    assert(lines == 14 && bands == 2 && strstr(text[0], "5/15 PICS"));
    assert(!strcmp(text[3], "XFORM+LIGHT   1.0   2.0"));
    assert(!strcmp(text[7], "OTHER DRAW   2.0   3.0"));
    assert(!strcmp(text[8], "CPU DRAW   3.0   4.0"));
    assert(!strcmp(text[9], "CPU ALL   5.0   6.0"));
    assert(!strcmp(text[11], "GPU PREV   7.0 999.9"));
    assert(!strcmp(text[12], "FLIP WORK   0.1   0.2"));

    s.fps = s.ticks = s.splits = s.late = s.hold_ticks = UINT_MAX;
    s.smooth = 1;
    s.wait.peak = UINT_MAX;
    s.hold = "A LONG REASON THAT EXCEEDS THE AVAILABLE SPACE";
    draw(READOUT_TIMES, s.hold, &s);
    assert(lines == 14 && strstr(text[12], "999.9"));
    return 0;
}
