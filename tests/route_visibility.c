#include <assert.h>
#include <math.h>
#include "draw/matrix.h"
#include "draw/ninja_state.h"
#include "effect/player_effect_assets.h"
#include "motion/mesh.h"
#include "object/route_guide.h"
#include "midpoint.h"

Model *player_effect_models[PLAYER_EFFECT_COUNT];
Motion *player_effect_motions[PLAYER_EFFECT_COUNT];
static RouteMarkerTask arrow;
static int midpoint, commands, paths, markers;
static float eye_z;

int port_is_midpoint(void)
{
    return midpoint;
}

Task *find_task(int id)
{
    assert(id == TASK_ROUTE_MARKER);
    ++commands;
    return &arrow.task;
}

void transform_point(Vec3 *src, Vec3 *dst)
{
    *dst = *src;
    dst->z -= eye_z;
}

float game_sqrt(float x)
{
    return sqrtf(x);
}

void njControl3D(Uint32 flags)
{
}
int njPushMatrixEx(void)
{
    return 1;
}
int njPopMatrixEx(void)
{
    return 1;
}
void njTranslateEx(Vec3 *v)
{
}
void njScaleEx(Vec3 *v)
{
}
void rotate_x(int angle)
{
}
void rotate_y(int angle)
{
}
void rotate_z(int angle)
{
}

int draw_motion_frame(Model *model, Motion *motion, int frame, int mode)
{
    assert(mode == MESH_SIMPLE && frame == 7);
    ++markers;
    return 1;
}

void njCnkEasyDrawObject(Model *model)
{
    ++paths;
}

static void run(int visible, int mid, int final)
{
    RouteMarker marker = {0};
    RouteTarget target = {
        .position = {0, 0, 300}, .marker_count = 1, .markers = &marker};
    RouteNode node = {0};
    Model path = {0};
    RouteGuide route = {.flags = ROUTE_GUIDING | ROUTE_AT_TARGET,
                        .targets = &target,
                        .target_count = 1,
                        .nodes = &node,
                        .paths = &path,
                        .frame = 7};
    if (visible) {
        route.flags |= ROUTE_TARGET_VISIBLE;
    }
    unsigned flags = route.flags;
    int before = visible ? MARKER_TRACKING : MARKER_FIXED;
    arrow.transition = before;
    commands = paths = markers = 0;
    midpoint = 1;
    eye_z = mid ? 1 : -1;
    draw_route_guide(&route.task);
    assert(markers == 1 && paths == 1);
    assert(!commands && route.flags == flags && arrow.transition == before);
    midpoint = 0;
    eye_z = final ? 1 : -1;
    draw_route_guide(&route.task);
    assert(markers == 2 && paths == 2);
    assert(!!(route.flags & ROUTE_TARGET_VISIBLE) == final);
    if (visible == final) {
        assert(!commands && arrow.transition == before);
    } else {
        assert(commands == 1 &&
               arrow.transition == (final ? MARKER_EXTEND : MARKER_RETRACT));
    }
}

int main(void)
{
    /* Cross the 300-unit visibility cutoff in either picture. Only
     * the final view may issue an arrow transition for the next tick. */
    view_secant = view_tangent = 1;
    for (int visible = 0; visible <= 1; ++visible) {
        for (int mid = 0; mid <= 1; ++mid) {
            for (int final = 0; final <= 1; ++final) {
                run(visible, mid, final);
            }
        }
    }
    return 0;
}
