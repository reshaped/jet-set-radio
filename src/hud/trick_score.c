#include "timing.h"
#include "hud/trick_display.h"

void init_trick_score(TrickScore *score, unsigned packed_multiplier_points)
{
    score->state = TRICK_SLIDE_IN;
    score->points = packed_multiplier_points & 0xffff;
    score->multiplier = packed_multiplier_points >> 16;
    score->x = TRICK_START_X;
    score->y = TRICK_POINTS_Y;
    score->z = TRICK_Z;
    score->timer = TRICK_SLIDE_TICKS;
}

void update_trick_score(TrickScore *score)
{
    switch (score->state) {
    case TRICK_SLIDE_IN:
        score->x = (float)TRICK_X + njSin(TRICK_SLIDE_ANGLE(score->timer)) *
                                        TRICK_SLIDE_DISTANCE;
        /* the original calls njSin a second time and drops the result */
        (void)njSin(TRICK_SLIDE_ANGLE(score->timer));
        score->y = TRICK_POINTS_Y;
        --score->timer;
        if (score->timer < 0) {
            score->timer = TRICK_SHORT_HOLD_TICKS;
            score->x = TRICK_X;
            score->y = TRICK_POINTS_Y;
            score->z = TRICK_Z;
            ++score->state;
        }
        break;
    case TRICK_HOLD:
        --score->timer;
        if (score->timer < 0) {
            delete_task(&score->task);
        }
        break;
    }
}
