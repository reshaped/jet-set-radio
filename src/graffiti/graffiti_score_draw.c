#include "graffiti/graffiti_score_sum.h"
#ifdef NONMATCHING
#include "wide.h"
#endif

#define SCORE_Z (-0.8F)

void draw_graffiti_score(GraffitiScore *score)
{
    float y;
    int i;
    if (queue_disabled) {
        return;
    }
    if (!show_graffiti_hud((Player *)find_task(TASK_PLAYER))) {
        return;
    }

#ifdef NONMATCHING
    wide_anchor = WIDE_LEFT;
#endif
    y = SCORE_TOP;
    for (i = 0; i < score->count; i++) {
        draw_aligned_digits(SCORE_RIGHT, y, SCORE_Z, score->points[i], 1,
                            DIGITS_POINTS);
        y += SCORE_ROW_HEIGHT;
    }
    for (i = 0; i < score->pending; i++) {
        draw_aligned_digits(SCORE_RIGHT, y, SCORE_Z,
                            score->points[score->count + i], 1, DIGITS_POINTS);
        if (score->bonus[score->count + i]) {
            draw_separated_digits(SCORE_RIGHT, y, SCORE_Z,
                                  score->bonus[score->count + i], 1,
                                  DIGITS_POINTS, DIGITS_PLUS);
        }
        y += SCORE_ROW_HEIGHT;
    }
#ifdef NONMATCHING
    wide_anchor = WIDE_MIDDLE;
#endif
}

#pragma opt_strength_reduction off
#pragma opt_common_subs off

void finish_graffiti_score(GraffitiScore *score)
{
    int total = 0;
    unsigned pending;
    int pair_limit, count, i;
    int *points;
    unsigned offset;

    for (pending = 0; (int)pending < score->pending; ++pending) {
        total = add_pending_points(total, score, pending);
    }

    /* the settled rows' total, in the loop graffiti_score_sum.h describes */
    count = score->count;
    i = 0;
    if (count > 0) {
        pair_limit = count - 2;
        if (count > 2) {
            offset = 0;
            do {
                total = add_score_pair(total, score->points, offset);
                i += 2;
                offset += 2 * sizeof(int);
            } while (i < pair_limit);
        }
        goto prepare_remainder;
    next_score:
        total += *score_at_offset(points, offset);
        ++i;
        offset += sizeof(int);
    check_remainder:
        if (i < count) {
            goto next_score;
        }
    }
    add_trick_points(total);
    return;

prepare_remainder:
    points = score->points;
    offset = i * sizeof(int);
    goto check_remainder;
}
