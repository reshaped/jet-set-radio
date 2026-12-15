#include "draw/matrix.h"
#include "draw/sprite_quad.h"
#include "timing.h"
#include "task/trail.h"
#ifdef NONMATCHING
#include "midpoint.h"
#endif

Trail *create_motion_trail(unsigned count, TrailSettings *settings)
{
    Trail *trail = syMalloc(sizeof(Trail));
    PREPEND_TRAIL(trails, trail);
    trail->updated = 0;
    trail->settings = *settings;
    trail->capacity = count;
    trail->strip = 0;
    return trail;
}

void update_motion_trail(Trail *trail, Vec3 *points, Vec3 *direction)
{
#ifdef NONMATCHING
    if (port_is_midpoint()) {
        return;
    }
#endif
    if (direction) {
        njCalcVector(0, direction, &trail->direction);
    } else {
        trail->direction.x = 0;
        trail->direction.y = 0;
        trail->direction.z = 0;
    }
    transform_point(&points[0], &trail->endpoints[0]);
    transform_point(&points[1], &trail->endpoints[1]);
    njProjectScreen(0, &points[0], &trail->screen[0]);
    njProjectScreen(0, &points[1], &trail->screen[1]);
    trail->updated = 1;
}

void retire_motion_trail(Trail *trail)
{
    trail->lifetime = 3 * GAME_TICKS_PER_SECOND;
    REMOVE_TRAIL(trails, trail);
    PREPEND_TRAIL(retired_trails, trail);
}
