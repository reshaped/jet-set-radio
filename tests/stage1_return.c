#include <assert.h>
#include "midpoint.h"
#include "player/player.h"
#include "stages/shibuya/spawn.h"
#include "task/attract_readiness.h"

int stage1_return_pending, stage_backdrop_active;
static CellVisibility cells[STAGE1_CELL_COUNT];
CellVisibility *stage_visibility = cells;
static Player player;
static int midpoint, count, drawn[4];

int port_is_midpoint(void)
{
    return midpoint;
}

Task *find_task(int id)
{
    assert(id == TASK_PLAYER);
    return &player.task;
}

int get_stage_area(void)
{
    return 0;
}

int get_stage_cell(void)
{
    return 7;
}

int shibuya_cell_area(int cell)
{
    return 0;
}

int stage1_area_status(int area)
{
    return AREA_READY;
}

void njControl3D(Uint32 flags)
{
}

void draw_stage1_special(int area)
{
    assert(0);
}

void draw_stage1_single(void)
{
    assert(player.view_region);
}

void draw_stage1_group0(int cell)
{
    assert(count < 4);
    drawn[count++] = cell;
}

void draw_stage1_group2(int cell)
{
}

void draw_stage1_group3(int cell)
{
}

void draw_stage1_group5(int cell)
{
}

static void draw(int at_midpoint)
{
    count = 0;
    midpoint = at_midpoint;
    draw_stage1_cells(0);
}

int main(void)
{
    TriggerRegion region = {0};
    int end = -1;
    for (int i = 0; i < STAGE1_CELL_COUNT; ++i) {
        cells[i].visible = &end;
    }
    /* in the port, a tick draws its midpoint picture, then its normal one.
     * only the normal picture sets or clears stage1_return_pending */
    player.view_region = &region;
    draw(1);
    assert(count == 1 && drawn[0] == 3 && !stage1_return_pending);
    draw(0);
    assert(count == 1 && drawn[0] == 3 && stage1_return_pending);

    /* both pictures of the next tick draw cells 1, 2 and 23 before the camera
     * cell, 7 */
    player.view_region = 0;
    for (int i = 1; i >= 0; --i) {
        draw(i);
        assert(count == 4 && drawn[0] == 1 && drawn[1] == 2 && drawn[2] == 23 &&
               drawn[3] == 7);
        assert(stage1_return_pending == i);
    }
    draw(0);
    assert(count == 1 && drawn[0] == 7);
    return 0;
}
