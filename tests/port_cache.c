#include <assert.h>
#include "cache.c"

/* the modes the two counters hold before the meter's cache page takes them.
 * cache_begin saves them, and cache_reset puts them back */
#define SAVED_MODE_0 0x0012
#define SAVED_MODE_1 0x0014

/* add first and second to the two counters inside one update, or one draw
 * when draw is set */
static void measure(int draw, unsigned first, unsigned second)
{
    cache_begin(draw);
    PMCTR(0) += first;
    PMCTR(1) += second;
    cache_end(draw);
}

int main(void)
{
    ReadoutSample sample = {0};
    PMCR(0) = SAVED_MODE_0;
    PMCR(1) = SAVED_MODE_1;
    /* the counters start 10 short of wrapping. cache_end must count across
     * the wrap */
    PMCTR(0) = PMCTR(1) = ~0U - 10;

    measure(CACHE_UPDATE, 80, 170);
    measure(1, 110, 270);
    measure(CACHE_UPDATE_TAIL, 20, 50);
    measure(1, 130, 290);
    assert(PMCR(0) == (PMCR_RUN | ISSUED) &&
           PMCR(1) == (PMCR_RUN | CPU_CYCLES));
    measure(0, 12, 19);
    measure(1, 17, 43);
    assert(PMCR(0) == (PMCR_RUN | IC_MISSES) &&
           PMCR(1) == (PMCR_RUN | OC_MISSES));
    measure(0, 33, 77);
    measure(1, 38, 40);
    measure(1, 42, 80);
    assert(PMCR(0) == (PMCR_RUN | IC_STALL) &&
           PMCR(1) == (PMCR_RUN | OC_STALL));
    cache_sample(&sample);
    assert(sample.update_cache.instructions == 100);
    assert(sample.update_cache.cycles == 220);
    assert(sample.update_cache.ic_misses == 12);
    assert(sample.update_cache.oc_misses == 19);
    assert(sample.update_cache.ic_stall == 33);
    assert(sample.update_cache.oc_stall == 77);
    assert(sample.draw_cache.instructions == 120);
    assert(sample.draw_cache.cycles == 280);
    assert(sample.draw_cache.ic_misses == 17);
    assert(sample.draw_cache.oc_misses == 43);
    assert(sample.draw_cache.ic_stall == 40);
    assert(sample.draw_cache.oc_stall == 60);

    /* cache_sample gives no mean until each of the three event pairs has a
     * sample. one update samples one pair of the update counts. the draw
     * counts have no sample at all */
    measure(0, 92, 120);
    cache_sample(&sample);
    assert(!sample.update_cache.cycles && !sample.draw_cache.cycles);
    measure(0, 11, 12);
    measure(0, 15, 20);
    /* cache_reset puts the saved modes back, and drops what was counted since
     * the last sample. one update after it has no mean */
    cache_reset();
    assert(PMCR(0) == SAVED_MODE_0 && PMCR(1) == SAVED_MODE_1);
    measure(0, 130, 240);
    cache_sample(&sample);
    assert(!sample.update_cache.cycles);
    cache_reset();
    return 0;
}
