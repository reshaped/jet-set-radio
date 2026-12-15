#include "menu/garage_assets.h"
#include "menu/selection_stats.h"

void draw_garage_stats(Task *task, int current)
{
    draw_selection_stats(garage_mode_positions, garage_mode_skaters, current,
                         0);
}
