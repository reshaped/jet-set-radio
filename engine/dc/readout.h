#ifndef DC_READOUT_H
#define DC_READOUT_H

/* the counts syTmrGetCount makes in a second */
#define COUNTS_PER_SECOND 781250
/* BLANK_COUNTS is syTmrGetCount's count for one vertical blank, at 50 Hz
 * under JGR_PAL50 and 59.94 Hz otherwise. ADAPTIVE_FPS names the picture rate
 * when every tick splits, and FIXED_FPS the rate when none does */
#ifdef JGR_PAL50
#define BLANK_COUNTS 15625U
#define ADAPTIVE_FPS "50 FPS"
#define FIXED_FPS "25 FPS"
#else
#define BLANK_COUNTS 13034U
#define ADAPTIVE_FPS "60 FPS"
#define FIXED_FPS "30 FPS"
#endif

enum ReadoutPage {
    READOUT_OFF,
    READOUT_FPS,
    READOUT_TIMES,
    READOUT_CACHE,
    READOUT_TASKS,
    READOUT_PHASES,
    READOUT_COUNT
};

/* a time's mean and peak, in syTmrGetCount counts */
typedef struct {
    unsigned mean, peak;
} ReadoutTime;

typedef struct {
    /* cycles is 0 while the counters have no reading */
    unsigned instructions, cycles, ic_misses, oc_misses;
    unsigned ic_stall, oc_stall; /* CPU cycles lost waiting on a miss */
} ReadoutCache;

/* Per picture. programs counts compiled lists, runs their strip groups,
 * hidden_runs the groups culled and skipped their vertex savings. */
typedef struct {
    unsigned candidates, projected, positions, normals;
    unsigned tested, outside,
        submitted; /* boxes, rejected boxes, strip vertices */
    unsigned programs, runs, hidden_runs, skipped;
    unsigned crossing,
        behind; /* meshes straddling the near plane, clipped points */
} ReadoutScenery;

/* The five scenery phases and other_draw partition draw on sampled pictures.
 * cpu includes draw. prepare runs inside the flip, after cpu. */
typedef struct {
    unsigned sampled, pictures;
    ReadoutTime visibility, project, materials, strips, modifier, residency,
        world;
    ReadoutTime other_draw, draw, cpu, ta, render, prepare;
} ReadoutPhases;

typedef struct {
    unsigned id; /* the callback's address, or 0 for the rest's total */
    unsigned time;
    const char *name;
} ReadoutTask;

/* each list's vertex data in 32-bit words, without the meter's own */
typedef struct {
    unsigned opaque, translucent, punch, opaque_modifier, trans_modifier;
} ReadoutLists;

/* the tasks page lists the READOUT_STEPS costliest update callbacks and the
 * READOUT_DRAWS costliest draw callbacks */
#define READOUT_STEPS 3
#define READOUT_DRAWS 4

/* the meter's counts over half a second or more. fps and tick_rate are per
 * second, and late, splits and ticks are counts. hold_ticks is the ticks left
 * in a hold as the sample ends. update's mean is per tick, and the other
 * times' means are per picture. other_cpu excludes draw and any update
 * before that picture. peaks can come from different pictures. */
typedef struct {
    unsigned fps, tick_rate, late, splits, ticks, hold_ticks;
    int wide, smooth;
    unsigned scenery_paths;
    const char *hold; /* why a tick drew no midpoint, or null */
    ReadoutTime update, draw, other_cpu, cpu, ta, render, busy, wait;
    ReadoutCache update_cache, draw_cache;
    unsigned world_tested, world_drawn, world_positions, world_packets;
    ReadoutScenery scenery;
    ReadoutPhases phases;
    ReadoutTask steps[READOUT_STEPS], draws[READOUT_DRAWS];
    ReadoutLists lists, peak_lists;
    unsigned shared_words; /* modifier words shared per picture */
    unsigned saved_words; /* translucent modifier words not sent to the TA */
    unsigned shadow_faces; /* fixed shadow faces removed per picture */
    unsigned shadow_tiles; /* tiles with no translucent receivers */
} ReadoutSample;

/* draw page's panel at the top right. draw notice centered low on the
 * screen, unless it is null or empty. sample is null until the meter's first
 * reading */
void readout_draw(int page, const char *notice, const ReadoutSample *sample);
/* a glyph's advance and height, in pixels */
enum { READOUT_ADVANCE = 12, READOUT_HEIGHT = 16 };
struct nj_debug_texture {
    unsigned short codebook[256][4];
    unsigned char glyphs[256][16];
};
/* the first of the codebook entries readout_font writes, which is all clear */
#define READOUT_FIRST_ENTRY 64
/* write the readout's glyphs, '(' to 'Z', into the upper half of font, the
 * debug font's atlas. it writes the codebook entries they use too */
void readout_font(struct nj_debug_texture *font);
/* print text in color with readout_font's glyphs, from x, y at the top left */
void readout_print(int x, int y, const char *text, unsigned color);

#endif
