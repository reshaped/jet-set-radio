#include "effect/ribbon.h"
#include <assert.h>
#include <string.h>

#ifndef GAME_RIBBON_DATA
int ribbon_endpoints[4] = {2, 4, 13, 27};
TextureCoord ribbon_uv[4] = {{0, 5}, {240, 245}, {12, 25}, {132, 145}};
#endif

/* the fewest pairs a ribbon shows, since one pair has no area */
#define MIN_SHOWN_PAIRS 2

static RibbonTask ribbon;
static Player player;
static int deletes, captures;

void delete_task(Task *task)
{
    assert(task == &ribbon.task);
    ++deletes;
}

void njGetMatrix(float matrix[4][4])
{
    assert(matrix == ribbon.task.matrix);
    ++captures;
    matrix[2][3] = 8.5F;
}

static void equal(Vec3 a, Vec3 b)
{
    assert(a.x == b.x && a.y == b.y && a.z == b.z);
}

static void check(int state, unsigned prior, int flags, int move)
{
    RibbonTask old;
    unsigned want, side, end, j;
    int active = flags == 3;
    memset(&ribbon, 0, sizeof(ribbon));
    ribbon.task.parent = &player.task;
    ribbon.count = prior;
    ribbon.visible = prior >= MIN_SHOWN_PAIRS;
    if (ribbon.visible) {
        ribbon.task.flags = TASK_MATRIX;
        ribbon.task.matrix[2][3] = 3.5F;
    }
    player.state = state;
    player.action_motion_flags = (flags & 1) ? 64 : 0;
    player.right_trigger_held = flags & 2;
    player.position_delta = (Vec3){move, -2 * move, 3 * move};
    for (side = 0; side < 2; ++side) {
        for (j = 0; j < 10; ++j) {
            for (end = 0; end < 2; ++end) {
                ribbon.history[side][j][end] =
                    (Vec3){side * 20 + j, end * 40 + j, j + end};
            }
        }
    }
    memcpy(&old, &ribbon, sizeof(old));
    deletes = captures = 0;
    update_ribbon(&ribbon.task);
    if (state == 10 || state == 11) {
        assert(deletes == 1 && captures == 0);
        assert(!memcmp(&ribbon, &old, sizeof(old)));
        return;
    }
    want = active ? prior + (prior < 3) : prior - (prior != 0);
    assert(!deletes && ribbon.count == want);
    assert(ribbon.visible == (want >= MIN_SHOWN_PAIRS) &&
           captures == ribbon.visible);
    /* update_ribbon sets TASK_MATRIX and captures task.matrix only while the
     * ribbon shows. a ribbon that hides leaves both as they were */
    assert(!!(ribbon.task.flags & TASK_MATRIX) ==
           (old.visible || ribbon.visible));
    assert(ribbon.task.matrix[2][3] ==
           (ribbon.visible ? 8.5F : old.task.matrix[2][3]));
    for (side = 0; side < 2; ++side) {
        for (end = 0; end < 2; ++end) {
            int k = ribbon_endpoints[2 * side + end];
            equal(ribbon.history[side][0][end], player.points[k]);
            for (j = 1; j < 10; ++j) {
                Vec3 v = old.history[side][j - 1][end];
                v.x += move;
                v.y -= 2 * move;
                v.z += 3 * move;
                equal(ribbon.history[side][j][end], v);
            }
        }
        if (want < MIN_SHOWN_PAIRS) {
            continue;
        }
        for (j = 0; j < want; ++j) {
            unsigned reverse = 2 * want - j - 1;
            unsigned color = ((255 * j / (want - 1)) << 24) | 0xffffff;
#ifdef GAME_RIBBON_DATA
            int u = 127 * j / (want - 1);
#else
            int forward_uv = 240 * j / (want - 1);
            int back_uv = 120 * j / (want - 1);
#endif
            equal(ribbon.points[side][j], ribbon.history[side][j][0]);
            equal(ribbon.points[side][reverse], ribbon.history[side][j][1]);
            assert(ribbon.colors[side][j] == color &&
                   ribbon.colors[side][reverse] == color);
#ifdef GAME_RIBBON_DATA
            assert(ribbon.uv[side][j].u == u && ribbon.uv[side][j].v == 0);
            assert(ribbon.uv[side][reverse].u == u &&
                   ribbon.uv[side][reverse].v == 127);
#else
            assert(ribbon.uv[side][j].u == forward_uv &&
                   ribbon.uv[side][j].v == 5 + forward_uv);
            assert(ribbon.uv[side][reverse].u == 12 + back_uv &&
                   ribbon.uv[side][reverse].v == 25 + back_uv);
#endif
        }
    }
}

int main(void)
{
    int state, flags, prior, step, n = 0;
    for (int i = 0; i < 30; ++i) {
        player.points[i] = (Vec3){i, 10 * i, -i};
    }
    for (state = 8; state <= 12; ++state) {
        for (flags = 0; flags < 4; ++flags) {
            for (prior = 0; prior <= 10; ++prior) {
                for (step = -2; step <= 2; ++step) {
                    check(state, prior, flags, step);
                    ++n;
                }
            }
        }
    }
    assert(n == 1100);
    return 0;
}
