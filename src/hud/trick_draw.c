#include "hud/trick_display.h"
#include "hud/digits.h"
#ifdef NONMATCHING
#include "wide.h"
#endif

void draw_trick_score(TrickScore *score)
{
    int width, height;

#ifdef NONMATCHING
    float saved_anchor = wide_anchor;
    wide_anchor = WIDE_LEFT;
#endif
    draw_digits(score->x, score->y, score->z, score->points, 1.0F,
                DIGITS_POINTS);
    if (score->multiplier > 1) {
        measure_digits(score->points, 1.0F, DIGITS_POINTS, &width, &height);
        draw_separated_digits(score->x + width, score->y, score->z,
                              score->multiplier, 1.0F, DIGITS_POINTS,
                              DIGITS_MULTIPLY);
    }
#ifdef NONMATCHING
    wide_anchor = saved_anchor;
#endif
}
