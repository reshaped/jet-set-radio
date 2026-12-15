#ifndef JGR_GRAFFITI_SCORE_SUM_H
#define JGR_GRAFFITI_SCORE_SUM_H

#include "graffiti/graffiti_score.h"

static inline int add_pending_points(int total, GraffitiScore *score,
                                     unsigned index)
{
    int slot = score->count + index;
    total += score->points[slot];
    total += score->bonus[slot];
    return total;
}

/* score_at_offset is the row offset bytes into points, and add_score_pair adds
 * that row and the next to total. update_graffiti_score and
 * finish_graffiti_score total the settled rows with them. they take two rows a
 * pass while more than two remain, then one a pass. each function sets up the
 * one-row passes at its prepare_remainder label. that label stands past the
 * function's return, as in the original's code */
static inline int *score_at_offset(int *points, unsigned offset)
{
    return (int *)((char *)points + offset);
}

static inline int add_score_pair(int total, int *points, unsigned offset)
{
    total += score_at_offset(points, offset)[0];
    total += score_at_offset(points, offset)[1];
    return total;
}

#endif
