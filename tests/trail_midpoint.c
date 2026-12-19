#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "draw/matrix.h"
#include "midpoint.h"
#include "task/trail.h"

int queue_disabled;
static int midpoint, draws, releases;
static float camera_x;
static unsigned drawn_count;
static Vec3 drawn[20];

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
    out->x += camera_x;
}

void njProjectScreen(NJS_MATRIX *matrix, Vec3 *point, SpritePoint *screen)
{
    assert(!matrix);
    *screen = (SpritePoint){point->x + camera_x, point->y};
}

void njColorBlendingMode(int target, int mode)
{
    assert(mode == (target ? 6 : 8));
}

void draw_trail_strip(TrailStrip *strip)
{
    assert(strip->count);
    assert(strip->count <= 10);
    drawn_count = strip->count;
    memcpy(drawn, strip->positions, 2 * drawn_count * sizeof *drawn);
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

static void check_motion(void)
{
    Trail trail = {.capacity = 3};
    Vec3 points[2] = {{10, 30, 4}, {15, 30, 4}};
    trails = &trail;
    begin_trail_frame();
    update_motion_trail(&trail, points, 0);
    draw_trails();
    begin_trail_frame();
    points[0] = (Vec3){30, 30, 6};
    update_motion_trail(&trail, points, 0);
    draw_trails();

    /* The new points are already available to both pictures. Only the
     * camera matrix changes between the draws. */
    begin_trail_frame();
    points[0] = (Vec3){70, 30, 10};
    midpoint = 1;
    camera_x = 2;
    update_motion_trail(&trail, points, 0);
    draw_trails();
    assert(drawn_count == 3 && drawn[0].x == 52 && drawn[0].z == .125F);
    assert(drawn[1].x == 17 && drawn[2].x == 20 && drawn[4].x == 10);
    assert(!trail.updated && trail.strip->count == 2);
    midpoint = 0;
    camera_x = 4;
    update_motion_trail(&trail, points, 0);
    draw_trails();
    assert(drawn_count == 3 && drawn[0].x == 74 && drawn[2].x == 30);
    assert(drawn[4].x == 10);

    Vec3 history[6];
    memcpy(history, drawn, sizeof history);
    begin_trail_frame();
    midpoint = 1;
    camera_x = 6;
    points[0].x = 90;
    update_motion_trail(&trail, points, 0);
    draw_trails();
    assert(drawn_count == 3 && drawn[0].x == 86);
    assert(drawn[2].x == 52 && drawn[4].x == 20);
    assert(!memcmp(history, trail.strip->positions, sizeof history));

    /* A clipped or back-facing tip must leave the old strip intact. */
    points[0].x = 2000;
    update_motion_trail(&trail, points, 0);
    draw_trails();
    assert(!memcmp(history, drawn, sizeof history));
    points[0].x = 90;
    update_motion_trail(&trail, points, &(Vec3){0, 0, -1});
    draw_trails();
    assert(!memcmp(history, drawn, sizeof history));
    midpoint = 0;
    draw_trails();
    assert(!trail.strip);
    request_trail_clear();
    draw_trails();
    assert(!detached_strips);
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
    points[0].x = 40;
    update_motion_trail(&trail, points, 0);
    draw_trails();
    assert(draws == 2 && !trail.updated && strip->count == 1);
    assert(drawn_count == 2 && drawn[0].x == 30 && drawn[2].x == 20);
    assert(strip->positions[0].x == 20 && trail.endpoints[0].z == .25F);

    midpoint = 0;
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
    check_motion();
}
