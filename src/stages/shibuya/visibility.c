#pragma opt_common_subs off
#include "stages/resources.h"
#include "stages/stage_cells.h"
#include "stages/stage_time.h"
#include "stages/group.h"
#include "stages/shibuya/spawn.h"
#include "task/attract_readiness.h"
#include "player/player.h"
#ifdef NONMATCHING
#include "midpoint.h"
#endif

/* draw_stage1_cells draws SCALE_VIEW_CELL in place of the camera's cell
 * while the skater is in a scale-view region */
#define SCALE_VIEW_CELL 3
#define RETURN_CELL_COUNT 3

void draw_stage1_cell(int cell);

#pragma opt_propagation off
int stage1_in_scale_view(void)
{
    Player *player = (Player *)find_task(TASK_PLAYER);
    if (player && player->view_region) {
        return 1;
    }
    return 0;
}

static inline void draw_visible_stage1_cells(int cell)
{
    int *visible;
    draw_stage1_cell(cell);
    visible = stage_visibility[cell].visible;
    while (*visible >= 0) {
        draw_stage1_cell(*visible);
        ++visible;
    }
}

static inline void set_return_pending(int pending)
{
#ifdef NONMATCHING
    /* an interpolated frame leaves stage1_return_pending as it is. the
     * tick's final draw then draws the same cells */
    if (port_is_midpoint()) {
        return;
    }
#endif
    stage1_return_pending = pending;
}

void draw_stage1_cells(Task *task)
{
    int cell;

    if (stage_backdrop_active) {
        njControl3D(0);
        draw_stage1_special(get_stage_area());
    }
    if (stage1_in_scale_view()) {
        njControl3D(0);
        draw_stage1_single();
        draw_visible_stage1_cells(SCALE_VIEW_CELL);
        set_return_pending(1);
    } else {
        /* the first draw after a scale-view region also draws return_cells
         * and each cell in their lists */
        if (stage1_return_pending) {
            unsigned i = 0;
            int return_cells[RETURN_CELL_COUNT] = {1, 2, 23};
            do {
                int return_cell = return_cells[i];
                draw_visible_stage1_cells(return_cell);
                ++i;
            } while (i < RETURN_CELL_COUNT);
            set_return_pending(0);
        }
        cell = get_stage_cell();
        if (cell >= 0) {
            draw_visible_stage1_cells(cell);
        }
    }
}

void draw_stage1_cell(int cell)
{
    if (stage1_area_status(shibuya_cell_area(cell)) == AREA_READY) {
        njControl3D(NJD_CONTROL_3D_SHADOW);
        draw_stage1_group0(cell);
        draw_stage1_group2(cell);
        draw_stage1_group3(cell);
        njControl3D(NJD_CONTROL_3D_TRANS_MODIFIER);
        draw_stage1_group5(cell);
    }
}
