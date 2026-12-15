#include "timing.h"
#include "menu/results.h"

#pragma opt_common_subs off
void rank_stage_score(StageResults *results, struct Player *player)
{
    int i = 0;
    int *thresholds = stage_rank_thresholds();

    (void)player;
    results->rank = 0;
#ifdef __MWERKS__
    while (thresholds[i] != -1) {
#else
    while (thresholds && i < 5 && thresholds[i] != -1) {
#endif
        if (thresholds[i] > results->total) {
            break;
        }
        results->rank++;
        i++;
    }
    if (results->rank > 5) {
        results->rank = 5;
    }
}

void rank_stage_time(StageResults *results, struct Player *player)
{
    int i = 0;
    int *thresholds = stage_rank_thresholds();

    (void)player;
    results->rank = 0;
#ifdef __MWERKS__
    while (thresholds[i] != -1) {
#else
    while (thresholds && i < 5 && thresholds[i] != -1) {
#endif
        int seconds = thresholds[i];
#ifdef __MWERKS__
#ifdef JGR_PAL50
        int ticks = seconds * GAME_TICKS_PER_SECOND;
#else
        int ticks = (seconds << 4) - seconds;
        ticks <<= 1;
#endif
#else
        long long ticks = (long long)seconds * GAME_TICKS_PER_SECOND;
#endif
        if (results->total > ticks) {
            break;
        }
        results->rank++;
        i++;
    }
    if (results->rank > 5) {
        results->rank = 5;
    }
}
