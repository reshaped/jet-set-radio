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
#ifdef NONMATCHING
    trail->tip_ready = 0;
#endif
    trail->settings = *settings;
    trail->capacity = count;
    trail->strip = 0;
    return trail;
}

#ifdef NONMATCHING
/* Both draws receive the new tick's points. Blend them before projecting
 * through the midpoint camera and task matrix. */
static void project_trail_tip(Trail *trail, Vec3 *points, Vec3 *direction)
{
    Vec3 endpoints[2];
    SpritePoint screen[2];
    trail->tip_ready = 0;
    if (trail->updated || !trail->strip || !trail->strip->count) {
        return;
    }
    if (direction) {
        Vec3 facing;
        njCalcVector(0, direction, &facing);
        if (facing.z < 0) {
            return;
        }
    }
    for (int i = 0; i < 2; ++i) {
        Vec3 p = trail_halfway(trail->previous_points[i], points[i]);
        transform_point(&p, &endpoints[i]);
        njProjectScreen(0, &p, &screen[i]);
    }
    if (trail_clipped(endpoints, screen)) {
        return;
    }
    for (int i = 0; i < 2; ++i) {
        trail->tip[i] = (Vec3){screen[i].x, screen[i].y, 1.0F / endpoints[i].z};
    }
    trail->tip_ready = 1;
}
#endif

void update_motion_trail(Trail *trail, Vec3 *points, Vec3 *direction)
{
#ifdef NONMATCHING
    if (port_is_midpoint()) {
        project_trail_tip(trail, points, direction);
        return;
    }
    trail->previous_points[0] = points[0];
    trail->previous_points[1] = points[1];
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
