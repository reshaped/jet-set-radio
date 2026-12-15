#include <assert.h>
#include <stdlib.h>
#include "draw/matrix.h"
#include "midpoint.h"
#include "task/trail.h"

int queue_disabled;
static int midpoint, draws, releases;

int port_is_midpoint(void)
{
    return midpoint;
}

void *syMalloc(unsigned size)
{
    assert(!midpoint);
    return calloc(1, size);
}

void syFree(void *p)
{
    assert(!midpoint);
    free(p);
}

void njCalcVector(NinjaMatrix *matrix, Vec3 *in, Vec3 *out)
{
    assert(!matrix);
    *out = *in;
}

void transform_point(Vec3 *in, Vec3 *out)
{
    *out = *in;
}

void njProjectScreen(NJS_MATRIX *matrix, Vec3 *point, SpritePoint *screen)
{
    assert(!matrix);
    *screen = (SpritePoint){point->x, point->y};
}

void njColorBlendingMode(int target, int mode)
{
    assert(mode == (target ? 6 : 8));
}

void draw_trail_strip(TrailStrip *strip)
{
    assert(strip->count);
    ++draws;
}

void detach_trail_strip(TrailStrip *strip)
{
    assert(!midpoint);
    PREPEND_TRAIL(detached_strips, strip);
}

void free_trail_strip(TrailStrip *strip)
{
    REMOVE_TRAIL(detached_strips, strip);
    syFree(strip->positions);
    syFree(strip->colors);
    syFree(strip->uv);
    syFree(strip);
    ++releases;
}

int main(void)
{
    Trail trail = {.capacity = 5};
    Vec3 points[2] = {{20, 30, 4}, {25, 30, 8}};
    trails = &trail;
    trail.settings.start_color[0].alpha = 1;
    update_motion_trail(&trail, points, 0);
    draw_trails();
    TrailStrip *strip = trail.strip;
    assert(draws == 1 && strip->count == 1 && strip->positions[0].z == .25F);

    begin_trail_frame();
    midpoint = 1;
    points[0].x = 30;
    update_motion_trail(&trail, points, 0);
    draw_trails();
    assert(draws == 2 && !trail.updated && strip->count == 1);
    assert(strip->positions[0].x == 20 && trail.endpoints[0].z == .25F);

    midpoint = 0;
    points[0].x = 40;
    update_motion_trail(&trail, points, 0);
    draw_trails();
    assert(draws == 3 && strip->count == 2);
    assert(strip->positions[0].x == 40 && strip->positions[2].x == 20);

    /* no update follows begin_trail_frame, so this draw detaches the strip and
     * fades it one step */
    begin_trail_frame();
    draw_trails();
    assert(!trail.strip && detached_strips == strip && strip->capacity == 4);
    assert(strip->colors[0].alpha == .75F);
    midpoint = 1;
    draw_trails();
    assert(draws == 5 && strip->capacity == 4 &&
           strip->colors[0].alpha == .75F);
    midpoint = 0;
    draw_trails();
    assert(draws == 6 && strip->capacity == 3 && strip->colors[0].alpha == .5F);

    request_trail_clear();
    midpoint = 1;
    draw_trails();
    assert(!releases && draws == 6);
    midpoint = 0;
    draw_trails();
    assert(releases == 1 && !detached_strips && draws == 6);
}
