#include "graffiti/graffiti_score_sum.h"

void init_graffiti_score(GraffitiScore *score)
{
    score->timer = SCORE_PAUSE_TICKS;
    score->active = 0;
    score->y = SCORE_TOP;
    score->pending = 0;
    score->count = 0;
}

#pragma opt_strength_reduction off
#pragma opt_common_subs off

void update_graffiti_score(GraffitiScore *score)
{
    Player *player = (Player *)find_task(TASK_PLAYER);
    int id, total;
    unsigned pending;
    int pair_limit, count, i;
    int *points;
    unsigned offset;

#ifdef NONMATCHING
    if (!player || player->state == PLAYER_STATE_FINISH ||
        player->state == PLAYER_STATE_STAGE_CLEAR) {
        delete_task(&score->task);
        return;
    }
#else
    if (player->state == PLAYER_STATE_FINISH ||
        player->state == PLAYER_STATE_STAGE_CLEAR) {
        delete_task(&score->task);
        return;
    }
#endif
    if (score->active) {
        for (id = player->prompt_task + 1; id <= player->last_point_task;
             ++id) {
            if (find_task(id)) {
                break;
            }
        }
        if (id > player->last_point_task) {
            --score->timer;
            if (score->timer < 0) {
                if (score->pending > 0) {
                    total = 0;
                    for (pending = 0; (int)pending < score->pending;
                         ++pending) {
                        total = add_pending_points(total, score, pending);
                    }
                    score->points[score->count] = total;
                    score->bonus[score->count] = 0;
                    score->pending = 0;
                    ++score->count;
                    score->y =
                        SCORE_TOP + score->count * (float)SCORE_ROW_HEIGHT;
                    score->timer = SCORE_PAUSE_TICKS;
                } else {
                    /* the settled rows' total, in the loop
                     * graffiti_score_sum.h describes */
                    total = 0;
                    count = score->count;
                    i = 0;
                    if (count > 0) {
                        pair_limit = count - 2;
                        if (count > 2) {
                            offset = 0;
                            do {
                                total = add_score_pair(total, score->points,
                                                       offset);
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
                    score->count = 0;
                    score->y = SCORE_TOP;
                    score->active = 0;
                }
            }
        } else {
            score->timer = SCORE_PAUSE_TICKS;
        }
    } else {
        score->timer = SCORE_PAUSE_TICKS;
    }
    return;

prepare_remainder:
    offset = i * sizeof(int);
    points = score->points;
    goto check_remainder;
}
