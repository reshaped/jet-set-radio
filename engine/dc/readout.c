#include <ninja.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "readout.h"

#ifdef DREAMCAST
void readout_band(NJS_POINT2COL *box);
#endif

/* the panel's right edge, top and line pitch in pixels, and its size in
 * characters. the stage clock's digits end at x 600, and the panel sits just
 * below them */
enum { RIGHT = 600, TOP = 108, LEADING = 18, COLUMNS = 32, LINES = 11 };

/* the notice's top, and the width of the screen it centers on, in pixels */
#define NOTICE_TOP 400
#define SCREEN_WIDTH 640

static struct {
    char text[LINES][COLUMNS + 1];
    int length[LINES];
    int count, width;
    unsigned color;
} panel;

/* add a line to the panel. a page must fit in LINES lines, and each line in
 * COLUMNS characters, the longest hold reason included. nothing checks the
 * lines. the width goes unchecked too, since the Dreamcast runtime has no
 * vsnprintf */
static void line(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    int length = vsprintf(panel.text[panel.count], format, args);
    va_end(args);
    panel.length[panel.count++] = length;
    if (panel.width < length) {
        panel.width = length;
    }
}

static unsigned limit(unsigned value, unsigned max)
{
    return value < max ? value : max;
}

/* syTmrGetCount's counts as tenths of a millisecond, rounded and at most
 * 9999. a tenth is COUNTS_PER_SECOND / 10000 counts, or 625 / 8 */
static unsigned tenths(unsigned counts)
{
    return (limit(counts, 9999 * 625 / 8) * 8 + 312) / 625;
}

static void timing(const char *name, ReadoutTime time)
{
    unsigned mean = tenths(time.mean);
    unsigned peak = tenths(time.peak);
    line("%6s %3u.%u %3u.%u", name, mean / 10, mean % 10, peak / 10, peak % 10);
}

static void times(const ReadoutSample *s)
{
    const char *mode = !s->smooth  ? "OFF"
                       : !s->hold  ? "ON"
                       : s->splits ? "MIXED"
                                   : "HELD";
    line("%2u FPS  %2u TICKS/S", limit(s->fps, 99), limit(s->tick_rate, 99));
    line("%s  " ADAPTIVE_FPS " %s", s->wide ? "16:9" : "4:3", mode);
    if (s->smooth && s->hold) {
        if (s->hold_ticks) {
            line("%.18s  %u TICKS", s->hold, limit(s->hold_ticks, 999));
        } else {
            line("%.18s", s->hold);
        }
    }
    line("SPLIT %u/%u  LATE %u", limit(s->splits, 999), limit(s->ticks, 999),
         limit(s->late, 999));
    line("%6s %5s %5s", "MS", "AVG", "PEAK");
    timing("STEP", s->update);
    timing("DRAW", s->draw);
    timing("TA", s->ta);
    timing("BUSY", s->busy);
    timing("RENDER", s->render);
    timing("WAIT", s->wait);
}

/* CPU cycles in a tenth of a millisecond, at 200 MHz */
#define TENTH_CYCLES 20000

static void cache_value(char *text, unsigned value, int stall)
{
    if (stall) {
        unsigned cost =
            value / TENTH_CYCLES + (value % TENTH_CYCLES >= TENTH_CYCLES / 2);
        sprintf(text, "%u.%u MS", cost / 10, cost % 10);
    } else {
        sprintf(text, "%u", value);
    }
}

static void cache(const char *label, const ReadoutSample *s, unsigned step,
                  unsigned draw, int stall)
{
    char update[11] = "--", picture[11] = "--";
    if (s->update_cache.cycles) {
        cache_value(update, step, stall);
    }
    if (s->draw_cache.cycles) {
        cache_value(picture, draw, stall);
    }
    line("%8s %10s %10s", label, update, picture);
}

static void counters(const ReadoutSample *s)
{
    const ReadoutCache *step = &s->update_cache, *draw = &s->draw_cache;
    line("%2u FPS  CACHE", limit(s->fps, 99));
    line("%8s %10s %10s", "", "STEP", "DRAW");
    cache("CYCLES", s, step->cycles, draw->cycles, 0);
    cache("INSTR", s, step->instructions, draw->instructions, 0);
    cache("IC MISS", s, step->ic_misses, draw->ic_misses, 0);
    cache("OC MISS", s, step->oc_misses, draw->oc_misses, 0);
    cache("IC STALL", s, step->ic_stall, draw->ic_stall, 1);
    cache("OC STALL", s, step->oc_stall, draw->oc_stall, 1);
}

static void task(const char *name, ReadoutTask row)
{
    if (!row.time) {
        return;
    }
    unsigned cost = tenths(row.time);
    if (row.id) {
        line("%s %7.7s %08X %3u.%u", name, row.name ? row.name : "", row.id,
             cost / 10, cost % 10);
    } else {
        line("%s    OTHER %3u.%u", name, cost / 10, cost % 10);
    }
}

static unsigned kib(unsigned words)
{
    return (limit(words, 9999 * 256) + 128) / 256;
}

static void lists(const char *label, ReadoutLists sizes)
{
    line("%4s %4u %4u %4u %4u", label, kib(sizes.opaque),
         kib(sizes.translucent), kib(sizes.punch), kib(sizes.shadows));
}

static void tasks(const ReadoutSample *s)
{
    line("%2u FPS  TASKS (MS)", limit(s->fps, 99));
    for (unsigned i = 0; i < READOUT_DRAWS; i++) {
        task("DRAW", s->draws[i]);
    }
    for (unsigned i = 0; i < READOUT_STEPS; i++) {
        task("STEP", s->steps[i]);
    }
    line(" KIB   OP   TP   PT SHAD");
    lists("AVG", s->lists);
    lists("PEAK", s->peak_lists);
}

/* the first line's colors, by the larger of the busy and render peaks. the
 * color is OVER_BUDGET at or over the budget, NEAR_BUDGET within a tenth
 * below it, and UNDER_BUDGET lower */
#define OVER_BUDGET 0xffff5050
#define NEAR_BUDGET 0xffffc040
#define UNDER_BUDGET 0xff60e080

static void format_page(int page, const ReadoutSample *s)
{
    panel.count = panel.width = 0;
    panel.color = 0xffffffff;
    if (!s) {
        line("-- FPS");
    } else if (page == READOUT_FPS) {
        line("%2u FPS", limit(s->fps, 99));
    } else {
        unsigned peak =
            s->busy.peak > s->render.peak ? s->busy.peak : s->render.peak;
        unsigned budget = s->smooth ? BLANK_COUNTS : 2 * BLANK_COUNTS;
        panel.color = peak >= budget           ? OVER_BUDGET
                      : peak > budget * 9 / 10 ? NEAR_BUDGET
                                               : UNDER_BUDGET;
        if (page == READOUT_TIMES) {
            times(s);
        } else if (page == READOUT_CACHE) {
            counters(s);
        } else {
            tasks(s);
        }
    }
}

/* the band's margins around its text, in pixels, and its color, a
 * translucent black */
#define BAND_MARGIN_X 6
#define BAND_MARGIN_Y 4
#define BAND_COLOR 0xa0000000

static void band(int x, int y, int width, int lines)
{
    float left = x - BAND_MARGIN_X, right = x + width + BAND_MARGIN_X;
    float top = y - BAND_MARGIN_Y,
          bottom = y + (lines - 1) * LEADING + READOUT_HEIGHT + BAND_MARGIN_Y;
    NJS_POINT2 points[4] = {
        {left, top}, {right, top}, {right, bottom}, {left, bottom}};
    NJS_COLOR colors[4];
    for (int i = 0; i < 4; i++) {
        colors[i].color = BAND_COLOR;
    }
    NJS_POINT2COL box = {points, colors, NULL, 4};
#ifdef DREAMCAST
    readout_band(&box);
#else
    njDrawPolygon2D(&box, 4, -1.0F, NJD_FILL | NJD_TRANSPARENT);
#endif
}

void readout_draw(int page, const char *notice, const ReadoutSample *sample)
{
    static int previous, ready;
    static ReadoutSample last;
    if (page != READOUT_OFF) {
        if (page != previous || ready != (sample != NULL) ||
            (sample && memcmp(&last, sample, sizeof last))) {
            format_page(page, sample);
            ready = sample != NULL;
            if (ready) {
                last = *sample;
            }
        }
        int width = panel.width * READOUT_ADVANCE;
        band(RIGHT - width, TOP, width, panel.count);
        for (int i = 0; i < panel.count; i++) {
            readout_print(RIGHT - panel.length[i] * READOUT_ADVANCE,
                          TOP + i * LEADING, panel.text[i],
                          i ? 0xffffffff : panel.color);
        }
    }
    previous = page;
    if (notice && *notice) {
        char text[COLUMNS + 1];
        int width = limit(strlen(notice), COLUMNS);
        memcpy(text, notice, width);
        text[width] = 0;
        int pixels = width * READOUT_ADVANCE;
        int x = (SCREEN_WIDTH - pixels) / 2;
        band(x, NOTICE_TOP, pixels, 1);
        readout_print(x, NOTICE_TOP, text, 0xffffffff);
    }
}
