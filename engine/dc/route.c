#include "route.h"
#if defined(DREAMCAST) && SHINE_SCENERY
#include "input/peripheral.h"
#endif

int route_connected(void)
{
#if defined(DREAMCAST) && SHINE_SCENERY
    const Peripheral *p = pdGetPeripheral(CONTROLLER_A);
    return p && p->support != 0;
#else
    return 1;
#endif
}

static void add(ReadoutTime *time, unsigned counts)
{
    time->mean += counts;
    if (time->peak < counts) {
        time->peak = counts;
    }
}

/* Keep only the slow tail of each distribution. Its smallest time is
 * at the root, so most samples need just one comparison per lane. */
static void replace_min(unsigned *tail, unsigned n, unsigned value)
{
    unsigned i = 0;
    while (2 * i + 1 < n) {
        unsigned child = 2 * i + 1;
        if (child + 1 < n && tail[child + 1] < tail[child]) {
            ++child;
        }
        if (value <= tail[child]) {
            break;
        }
        tail[i] = tail[child];
        i = child;
    }
    tail[i] = value;
}

static void sample(unsigned n, unsigned tail[3][n], PictureCost cost)
{
    unsigned times[] = {cost.cpu, cost.ta, cost.render};
    for (unsigned i = 0; i < 3; ++i) {
        if (times[i] > tail[i][0]) {
            replace_min(tail[i], n, times[i]);
        }
    }
}

/* After the last flip discard unused slots and any ranks below P95. */
static PictureCost p95(unsigned n, unsigned tail[3][n], unsigned pictures)
{
    for (unsigned i = 0; i < 3; ++i) {
        for (unsigned j = n - 1; j > pictures / 20; --j) {
            replace_min(tail[i], j, tail[i][j]);
        }
    }
    return (PictureCost){
        .cpu = tail[0][0], .ta = tail[1][0], .render = tail[2][0]};
}

static void picture(RouteSample *route, PictureCost cost)
{
    sample(ALL_TAIL, route->all_tail, cost);
    add(&route->busy, cost.cpu + cost.ta);
    add(&route->ta, cost.ta);
    add(&route->render, cost.render);
    add(&route->dma, cost.dma);
    route->dma_bytes += cost.dma_bytes;
    route->gpu_over += cost.render > BLANK_COUNTS;
    route->busy_over += cost.cpu + cost.ta > BLANK_COUNTS;
}

static unsigned pair_busy(const RouteTick *pair)
{
    return pair->mid.cpu + pair->mid.ta + pair->final.cpu + pair->final.ta;
}

void route_tick(RouteSample *route, unsigned blanks, unsigned mid_blanks,
                unsigned update, const PictureCost *midpoint, PictureCost final)
{
    ++route->ticks;
    route->blanks += blanks;
    if (route->slowest_tick < blanks) {
        route->slowest_tick = blanks;
    }
    add(&route->update, update);
    unsigned final_blanks = blanks > mid_blanks ? blanks - mid_blanks : 0U;
    RouteTick tick = {.tick = route->ticks,
                      .mid_blanks = mid_blanks,
                      .final_blanks = final_blanks,
                      .final = final};
    if (midpoint) {
        ++route->splits;
        tick.mid = *midpoint;
        route->mid_gaps += mid_blanks > 1;
        route->final_gaps += final_blanks > 1;
        RouteTick *worst = &route->worst_pair;
        unsigned longest = worst->mid_blanks + worst->final_blanks;
        if (blanks > longest ||
            (blanks == longest && pair_busy(&tick) > pair_busy(worst))) {
            *worst = tick;
        }
        sample(SPLIT_TAIL, route->mid_tail, *midpoint);
        sample(SPLIT_TAIL, route->final_tail, final);
        add(&route->midpoint, midpoint->cpu + midpoint->ta);
        add(&route->final, final.cpu + final.ta);
        add(&route->mid_render, midpoint->render);
        add(&route->final_render, final.render);
        picture(route, *midpoint);
    } else if (!route->first_single) {
        route->first_single = route->ticks;
    }
    if (!route->first_gap.tick &&
        (mid_blanks > 1 || final_blanks > (midpoint ? 1 : 2))) {
        route->first_gap = tick;
    }
    picture(route, final);
}

void route_finish(RouteSample *route, unsigned shown, unsigned elapsed)
{
    /* At most two displayed pictures per tick over ten seconds of play. */
    route->shown = shown;
    route->fps =
        elapsed ? (shown * COUNTS_PER_SECOND + elapsed / 2) / elapsed : 0;
    if (!route->ticks) {
        return;
    }
    unsigned pictures = route->ticks + route->splits;
    route->p95 = p95(ALL_TAIL, route->all_tail, pictures);
    route->update.mean /= route->ticks;
    route->busy.mean /= pictures;
    route->ta.mean /= pictures;
    route->render.mean /= pictures;
    route->dma.mean /= pictures;
    route->dma_bytes /= pictures;
    if (route->splits) {
        route->mid_p95 = p95(SPLIT_TAIL, route->mid_tail, route->splits);
        route->final_p95 = p95(SPLIT_TAIL, route->final_tail, route->splits);
        route->midpoint.mean /= route->splits;
        route->final.mean /= route->splits;
        route->mid_render.mean /= route->splits;
        route->final_render.mean /= route->splits;
    }
}
