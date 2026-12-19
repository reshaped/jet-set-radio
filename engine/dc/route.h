#ifndef DC_ROUTE_H
#define DC_ROUTE_H

#include "readout.h"

typedef struct {
    unsigned cpu, ta, render;
    unsigned dma, dma_bytes;
} PictureCost;

typedef struct {
    unsigned tick, mid_blanks, final_blanks;
    PictureCost mid, final;
} RouteTick;

/* The 95th percentile is at index n / 20 in descending order. */
enum {
    ROUTE_MAX_TICKS = 300,
    ALL_TAIL = 2 * ROUTE_MAX_TICKS / 20 + 1,
    SPLIT_TAIL = ROUTE_MAX_TICKS / 20 + 1
};

/* Sample complete game ticks between two display counter readings.
 * A split contributes two pictures but only one update. */
typedef struct {
    unsigned ticks, splits, blanks, shown, slowest_tick, fps;
    unsigned mid_gaps, final_gaps;
    int wide, smooth;
    unsigned scenery_paths;
    ReadoutTime update, busy, ta, render, midpoint, final;
    ReadoutTime mid_render, final_render;
    ReadoutTime dma;
    unsigned dma_bytes;
    unsigned gpu_over, busy_over;
    int details;
    unsigned first_single;
    RouteTick first_gap, worst_pair;
    PictureCost p95, mid_p95, final_p95;
    unsigned all_tail[3][ALL_TAIL], mid_tail[3][SPLIT_TAIL],
        final_tail[3][SPLIT_TAIL];
} RouteSample;

/* A single-picture tick has no midpoint and zero mid_blanks. */
void route_tick(RouteSample *route, unsigned blanks, unsigned mid_blanks,
                unsigned update, const PictureCost *midpoint,
                PictureCost final);
void route_finish(RouteSample *route, unsigned shown, unsigned elapsed);
/* Whether controller A is still attached. */
int route_connected(void);
void readout_route(const RouteSample *route);

#endif
