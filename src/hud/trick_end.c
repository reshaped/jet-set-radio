#include "hud/trick_display.h"

void finish_trick_score(TrickScore *score)
{
    add_trick_points(score->points * score->multiplier);
}
