#include <ninja.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "route.h"
#include "shine_stage.h"
#include "readout.h"

#ifdef DREAMCAST
void readout_band(NJS_POINT2COL *box);
#endif

#if !defined(SHINE_SCENERY) || SHINE_SCENERY
/* Any fallback in a sample takes precedence over its successful draws. */
static const char *world_path(unsigned paths)
{
    if (paths & SHNW_FULL) {
        return "FULL";
    }
    if (paths & SHNW_HEAP) {
        return "HEAP";
    }
    if (paths & SHNW_DISC) {
        return "DISC";
    }
    if (paths & SHNW_FORMAT) {
        return "DATA";
    }
    if (paths & SHNW_TEXTURE) {
        return "TEX";
    }
    if (paths & SHNW_LIMIT) {
        return "LIMIT";
    }
    if (paths & SHNW_PENDING) {
        return "LOAD";
    }
    if (paths & SHNW_MISSING) {
        return "BOUND";
    }
    if (paths & SHNW_EXIT) {
        return "EXIT";
    }
#ifdef DREAMCAST
    return paths & SHNW_DRAWN ? "SHNW" : "NONE";
#else
    return paths & SHNW_DRAWN ? "SHNW" : "SHINE";
#endif
}
#endif

static const char *scenery_path(const ReadoutSample *s)
{
#if defined(SHINE_SCENERY) && !SHINE_SCENERY
    (void)s;
    return "BASELINE";
#else
    return world_path(s->scenery_paths);
#endif
}

/* the panel's right edge, top and line pitch in pixels, and its size in
 * characters. the stage clock's digits end at x 600, and the panel sits just
 * below them */
enum { RIGHT = 600, TOP = 108, LEADING = 18, COLUMNS = 32, LINES = 14 };

/* the notice's top, and the width of the screen it centers on, in pixels */
#define NOTICE_TOP 400
#define SCREEN_WIDTH 640

static struct {
    char text[LINES][COLUMNS + 1];
    int length[LINES];
    int count, width;
    unsigned color;
} panel;

/* The runtime has no vsnprintf. Bound every field to fit COLUMNS. */
static void line(const char *format, ...)
{
    if (panel.count == LINES) {
        return;
    }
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
    line("%2u FPS  %2u TICKS/S  %s", limit(s->fps, 99), limit(s->tick_rate, 99),
         scenery_path(s));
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
    timing("OTHER CPU", s->other_cpu);
    timing("CPU", s->cpu);
    timing("TA", s->ta);
    timing("BUSY", s->busy);
    timing("RENDER", s->render);
    timing("WAIT", s->wait);
}

static void phases(const ReadoutSample *s)
{
    const ReadoutPhases *p = &s->phases;
    line("%2u FPS %s %u/%u PICS", limit(s->fps, 99), scenery_path(s),
         limit(p->sampled, 999), limit(p->pictures, 999));
    if (!p->sampled) {
        line("NO SAMPLES");
        return;
    }
    line("SCENERY MS %5s %5s", "AVG", "PEAK");
    timing("TREE+CULL", p->visibility);
    if (s->scenery_paths & SHNW_DRAWN) {
        timing("BANK CACHE", p->residency);
        timing("SHNW DRAW", p->world);
    } else {
        timing("XFORM+LIGHT", p->project);
        timing("STRIPS", p->strips);
    }
    timing("MATERIALS", p->materials);
    timing("MODIFIERS", p->modifier);
    timing("OTHER DRAW", p->other_draw);
    timing("CPU DRAW", p->draw);
    timing("CPU ALL", p->cpu);
    timing("TA WAIT", p->ta);
    timing("GPU PREV", p->render);
    timing("FLIP WORK", p->prepare);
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
    line("%2u FPS  CACHE %s", limit(s->fps, 99), scenery_path(s));
    line("%8s %10s %10s", "", "STEP", "DRAW");
    cache("CYCLES", s, step->cycles, draw->cycles, 0);
    cache("INSTR", s, step->instructions, draw->instructions, 0);
    cache("IC MISS", s, step->ic_misses, draw->ic_misses, 0);
    cache("OC MISS", s, step->oc_misses, draw->oc_misses, 0);
    cache("IC STALL", s, step->ic_stall, draw->ic_stall, 1);
    cache("OC STALL", s, step->oc_stall, draw->oc_stall, 1);
#if !defined(SHINE_SCENERY) || SHINE_SCENERY
    if (s->scenery_paths & SHNW_DRAWN) {
        line("SHNW BLOCKS %5u / %5u", limit(s->world_drawn, 99999),
             limit(s->world_tested, 99999));
        line("POS %6u PACKETS %6u", limit(s->world_positions, 999999),
             limit(s->world_packets, 999999));
    }
#endif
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
    line("%4s %4u %4u %4u %4u %4u", label, kib(sizes.opaque),
         kib(sizes.translucent), kib(sizes.punch), kib(sizes.opaque_modifier),
         kib(sizes.trans_modifier));
}

static void tasks(const ReadoutSample *s)
{
    line("%2u FPS  TASKS (MS) %s", limit(s->fps, 99), scenery_path(s));
    for (unsigned i = 0; i < READOUT_DRAWS; i++) {
        task("DRAW", s->draws[i]);
    }
    for (unsigned i = 0; i < READOUT_STEPS; i++) {
        task("STEP", s->steps[i]);
    }
    line(" KIB   OP   TP   PT   OM   TM");
    lists("AVG", s->lists);
    lists("PEAK", s->peak_lists);
    if (s->shared_words) {
        line("SHARED OM+TM %4u KIB", kib(s->shared_words));
        line("TM SKIP %3u/300 TILES %3u KIB", limit(s->shadow_tiles, 300),
             kib(s->saved_words));
    }
    if (s->shadow_faces) {
        line("SHADOW SKIP %6u FACES", limit(s->shadow_faces, 999999));
    }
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
        } else if (page == READOUT_PHASES) {
            phases(s);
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

static void band(int x, int y, int width, int lines, int pitch)
{
    float left = x - BAND_MARGIN_X, right = x + width + BAND_MARGIN_X;
    float top = y - BAND_MARGIN_Y,
          bottom = y + (lines - 1) * pitch + READOUT_HEIGHT + BAND_MARGIN_Y;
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

#if !defined(SHINE_SCENERY) || SHINE_SCENERY
static void centered(int y, const char *text, unsigned color)
{
    int width = strlen(text) * READOUT_ADVANCE;
    readout_print((SCREEN_WIDTH - width) / 2, y, text, color);
}

static void cost_row(int y, const char *name, PictureCost cost, unsigned color)
{
    char text[COLUMNS + 1];
    unsigned cpu = tenths(cost.cpu);
    unsigned ta = tenths(cost.ta);
    unsigned gpu = tenths(cost.render);
    sprintf(text, "%-14.14s %3u.%u %3u.%u %3u.%u", name, cpu / 10, cpu % 10,
            ta / 10, ta % 10, gpu / 10, gpu % 10);
    centered(y, text, color);
}

static int tick_rows(int y, const char *label, const RouteTick *tick)
{
    char text[COLUMNS + 1];
    sprintf(text, "%s  TICK %u", label, limit(tick->tick, 999));
    centered(y, text, 0xff70e8ff);
    if (tick->mid_blanks) {
        sprintf(text, "MID %uV", limit(tick->mid_blanks, 9999));
        y += LEADING;
        cost_row(y, text, tick->mid,
                 tick->mid_blanks > 1 ? OVER_BUDGET : 0xffffffff);
    }
    sprintf(text, "%s %uV", tick->mid_blanks ? "FINAL" : "SINGLE",
            limit(tick->final_blanks, 9999));
    unsigned budget = tick->mid_blanks ? 1 : 2;
    cost_row(y + LEADING, text, tick->final,
             tick->final_blanks > budget ? OVER_BUDGET : 0xffffffff);
    return y + 2 * LEADING;
}

static void route_details(const RouteSample *route)
{
    int height = 7 + (route->splits ? 5 : 0) + (route->first_gap.tick != 0) +
                 (route->first_gap.mid_blanks != 0) +
                 (route->smooth && route->first_single);
    int width = COLUMNS * READOUT_ADVANCE;
    int y = (480 - (height - 1) * LEADING - READOUT_HEIGHT) / 2;
    band((SCREEN_WIDTH - width) / 2, y, width, height, LEADING);
    centered(y, "P95 MS           CPU    TA   GPU", 0xffffc040);
    cost_row(y + LEADING, "ALL PICTURES", route->p95, 0xffffffff);
    y += 2 * LEADING;
    if (route->splits) {
        cost_row(y, "MID", route->mid_p95, 0xffffffff);
        cost_row(y + LEADING, "FINAL", route->final_p95, 0xffffffff);
        y += 2 * LEADING;
    }
    if (route->smooth && route->first_single) {
        char text[COLUMNS + 1];
        sprintf(text, "FIRST SINGLE  TICK %u", limit(route->first_single, 999));
        centered(y, text, 0xff70e8ff);
        y += LEADING;
    }
    if (route->first_gap.tick) {
        y = tick_rows(y, "FIRST GAP", &route->first_gap);
    } else {
        centered(y, "NO DISPLAY GAPS", 0xff70e8ff);
        y += LEADING;
    }
    if (route->splits) {
        y = tick_rows(y, "WORST PAIR", &route->worst_pair);
    }
    char text[COLUMNS + 1];
    unsigned avg = tenths(route->dma.mean);
    unsigned peak = tenths(route->dma.peak);
    sprintf(text, "OVER 1V  GPU %3u  BUSY %3u", limit(route->gpu_over, 999),
            limit(route->busy_over, 999));
    centered(y, text, route->gpu_over ? OVER_BUDGET : 0xff70e8ff);
    sprintf(text, "DMA MS  AVG %3u.%u  PEAK %3u.%u", avg / 10, avg % 10,
            peak / 10, peak % 10);
    centered(y + LEADING, text, 0xffffffff);
    sprintf(text, "DMA KIB  AVG %4u", limit(route->dma_bytes >> 10, 9999));
    centered(y + 2 * LEADING, text, 0xffffffff);
    centered(y + 3 * LEADING, "L+R+UP SUMMARY   L+R+X RETURN", 0xffffc040);
}

void readout_route(const RouteSample *route)
{
    if (route->details) {
        route_details(route);
        return;
    }
    const struct {
        const char *name;
        ReadoutTime time;
    } rows[] = {{"UPDATE", route->update},
                {"BUSY", route->busy},
                {"TA", route->ta},
                {"RENDER", route->render},
                {"MID BUSY", route->midpoint},
                {"FINAL BUSY", route->final},
                {"MID GPU", route->mid_render},
                {"FINAL GPU", route->final_render}};
    int count = route->splits ? 8 : 4;
    int height = count + 6 + (route->splits != 0);
    int width = COLUMNS * READOUT_ADVANCE;
    int y = (480 - (height - 1) * LEADING - READOUT_HEIGHT) / 2;
    char text[COLUMNS + 1];
    band((SCREEN_WIDTH - width) / 2, y, width, height, LEADING);
    sprintf(text, "LIVE ROUTE  %s %s  %s", world_path(route->scenery_paths),
            route->wide ? "16:9" : "4:3", route->smooth ? "ADAPTIVE" : "FIXED");
    centered(y, text, 0xffffffff);
    sprintf(text, "SHOWN %u/%u VBLANKS  %u FPS", limit(route->shown, 9999),
            limit(route->blanks, 9999), limit(route->fps, 99));
    centered(y + LEADING, text, 0xff70e8ff);
    sprintf(text, "SPLIT %u/%u TICKS", limit(route->splits, 9999),
            limit(route->ticks, 9999));
    centered(y + 2 * LEADING, text, 0xffffffff);
    sprintf(text, "WORST TICK %u VBLANKS", route->slowest_tick);
    centered(y + 3 * LEADING, text,
             route->slowest_tick > 2 ? OVER_BUDGET : 0xffffffff);
    y += 4 * LEADING;
    if (route->splits) {
        sprintf(text, "GAPS  MID %u  FINAL %u", limit(route->mid_gaps, 999),
                limit(route->final_gaps, 999));
        centered(y, text,
                 route->mid_gaps || route->final_gaps ? OVER_BUDGET
                                                      : 0xffffffff);
        y += LEADING;
    }
    centered(y, "MS              AVG   PEAK", 0xffffc040);
    for (int i = 0; i < count; ++i) {
        unsigned mean = tenths(rows[i].time.mean);
        unsigned peak = tenths(rows[i].time.peak);
        sprintf(text, "%-12s  %3u.%u  %3u.%u", rows[i].name, mean / 10,
                mean % 10, peak / 10, peak % 10);
        y += LEADING;
        centered(y, text, 0xffffffff);
    }
    centered(y + LEADING, "L+R+UP DETAILS   L+R+X RETURN", 0xffffc040);
}
#endif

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
        band(RIGHT - width, TOP, width, panel.count, LEADING);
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
        band(x, NOTICE_TOP, pixels, 1, LEADING);
        readout_print(x, NOTICE_TOP, text, 0xffffffff);
    }
}
