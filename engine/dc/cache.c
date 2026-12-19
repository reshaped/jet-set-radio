/* the cache page's counts, from the SH-4's two performance counters. PMCR(n)
 * is counter n's control register, and PMCTR(n) the low 32 bits of its
 * 48-bit count */
#include "cache.h"

#ifdef DREAMCAST
#define PMCR(n) (*(volatile unsigned short *)(0xff000084 + (n) * 4))
#define PMCTR(n) (*(volatile unsigned *)(0xff100008 + (n) * 8))
#else
static unsigned short control[2];
static unsigned counter[2];
#define PMCR(n) control[n]
#define PMCTR(n) counter[n]
#endif

enum {
    PMCR_RUN = 0xc000,
    IC_MISSES = 0x08,
    OC_MISSES = 0x0f,
    ISSUED = 0x13,
    CPU_CYCLES = 0x23,
    IC_STALL = 0x24,
    OC_STALL = 0x25
};

enum { ISSUE, MISSES, STALLS, PAIRS };
static const unsigned short events[PAIRS][2] = {
    {ISSUED, CPU_CYCLES}, {IC_MISSES, OC_MISSES}, {IC_STALL, OC_STALL}};

typedef struct {
    unsigned first, second, samples;
} Counts;

typedef struct {
    Counts counts[PAIRS];
} Zone;

static Zone zone[2];
static unsigned short saved[2];
static unsigned start[2];
static int active, pair;

void cache_begin(enum CachePhase phase)
{
    /* each update moves the two counters on to the next pair of events. the
     * pictures after it count the same pair, a split tick's midpoint and
     * final picture alike */
    if (phase == CACHE_UPDATE) {
        if (!active) {
            saved[0] = PMCR(0);
            saved[1] = PMCR(1);
            active = 1;
            pair = ISSUE;
        } else if (++pair == PAIRS) {
            pair = ISSUE;
        }
        PMCR(0) = 0;
        PMCR(1) = 0;
        PMCR(0) = PMCR_RUN | events[pair][0];
        PMCR(1) = PMCR_RUN | events[pair][1];
    }
    start[0] = PMCTR(0);
    start[1] = PMCTR(1);
}

void cache_end(enum CachePhase phase)
{
    /* an update's or a picture's count fits in 32 bits. so the difference
     * of the low words is exact */
    unsigned first = PMCTR(0) - start[0];
    unsigned second = PMCTR(1) - start[1];
    Counts *counts = &zone[phase == CACHE_DRAW].counts[pair];
    counts->first += first;
    counts->second += second;
    if (phase != CACHE_UPDATE_TAIL) {
        ++counts->samples;
    }
}

/* return the mean counts per update, for draw 0, or per picture. all are 0
 * while any pair has no sample, and the page prints dashes for them */
static ReadoutCache mean(int draw)
{
    Counts *counts = zone[draw].counts;
    for (int i = 0; i < PAIRS; ++i) {
        if (!counts[i].samples) {
            return (ReadoutCache){0};
        }
        counts[i].first /= counts[i].samples;
        counts[i].second /= counts[i].samples;
    }
    return (ReadoutCache){counts[ISSUE].first,  counts[ISSUE].second,
                          counts[MISSES].first, counts[MISSES].second,
                          counts[STALLS].first, counts[STALLS].second};
}

void cache_sample(ReadoutSample *sample)
{
    sample->update_cache = mean(0);
    sample->draw_cache = mean(1);
    zone[0] = zone[1] = (Zone){0};
}

void cache_reset(void)
{
    if (active) {
        PMCR(0) = 0;
        PMCR(1) = 0;
        PMCR(0) = saved[0];
        PMCR(1) = saved[1];
        active = 0;
        zone[0] = zone[1] = (Zone){0};
    }
}
