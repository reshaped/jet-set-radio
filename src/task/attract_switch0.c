#include "task/attract_switch.h"
#include "stages/group.h"
#include "stages/stage_cells.h"
#include "task/attract_readiness.h"
#include "collision/geometry.h"
#include "stages/maps.h"

static int previous_cell;

void init_stage1_area_switch(Task *task)
{
    previous_cell = stage_start_cell;
}

void end_stage1_area_switch(Task *task)
{
}

void switch_stage1_cell_textures(Task *task, int cell, int old)
{
    /* the original makes this call and drops its result */
    (void)shibuya_cell_area(old);
    switch (cell) {
    case 1:
    case 2:
    case 3:
        /* update_stage1_area_switch loads for these cells */
        break;
    default:
        if (old == 58 && cell == 57) {
            release_area_textures(1);
            release_area_textures(2);
            load_area_textures(task, 3);
        } else if (old == 57 && cell == 58) {
            release_area_textures(2);
            release_area_textures(3);
            load_area_textures(task, 1);
        } else if (old == 53 && cell == 52) {
            release_area_textures(1);
            release_area_textures(3);
            load_area_textures(task, 2);
        } else if (old == 52 && cell == 53) {
            release_area_textures(1);
            release_area_textures(2);
            load_area_textures(task, 3);
        }
        break;
    }
}

void update_stage1_area_switch(Task *task)
{
    select_start_cell(stage1_camera);
    /* the camera map numbers areas from one: its area 1 is area 0 */
    if (stage_start_area == 1 && stage_start_cell != previous_cell) {
        previous_cell = stage_start_cell;
        switch (stage_start_cell) {
        case 1:
            if (stage_reference_side(&stage1_area_plane) > 0) {
                release_area_textures(2);
                release_area_textures(3);
                load_area_textures(task, 1);
            }
            break;
        case 2:
            release_area_textures(1);
            release_area_textures(2);
            load_area_textures(task, 3);
            break;
        case 3:
            release_area_textures(1);
            release_area_textures(3);
            load_area_textures(task, 2);
            break;
        }
    }
}

void stage1_area_quad_callback(Task *task, int index, int result)
{
}
