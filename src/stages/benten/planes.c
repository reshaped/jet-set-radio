#include "stages/lights.h"
#include "stages/group.h"
#include "stages/benten/district.h"

/* the light fade takes 30 ticks in every release. that is a second outside
 * PAL50, and 1.2 seconds at PAL50's 25 ticks a second */
#define LIGHT_FADE_TICKS 30

void stage3_targets_complete(Task *task)
{
    (void)task;
}

void stage3_timeout(void)
{
}

void register_stage3_planes(void)
{
    register_stage_plane(&stage3_plane_0);
    register_stage_plane(&stage3_plane_1);
    register_stage_plane(&stage3_plane_2);
    register_stage_plane(&stage3_plane_3);
}

void update_stage3_lighting(int cell)
{
    fade_to_cell_light(cell, LIGHT_FADE_TICKS);
    fade_to_cell_colors(cell, LIGHT_FADE_TICKS);
}
