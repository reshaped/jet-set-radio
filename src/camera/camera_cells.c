#include "stages/stage_cells.h"
#include "stages/cell_search.h"
#include "camera/camera.h"

CameraMap *stage_camera_map;
CameraPoint camera_target;
int camera_area;
int camera_cell;

void init_camera_cells(void)
{
    stage_camera_map = 0;
    camera_target.valid = 0;
    camera_area = 0;
    camera_cell = 0;
}

void reset_camera_target(void)
{
    camera_target.valid = 0;
}

#pragma opt_propagation off
void update_camera_cell(void)
{
    unsigned base;
    Vec3 *point;
    unsigned i, j;
    CameraCell *cell;

    if (camera_target.valid && stage_camera_map) {
        point = &camera_target.point;
        for (i = 0, base = 0; i < stage_camera_map->count;
             base += sizeof(CameraCell), ++i) {
            cell = (CameraCell *)((char *)stage_camera_map->cells + base);
            if (!in_bounds(point, &cell->bounds)) {
                continue;
            }
            SEARCH_VOLUMES(cell, point, include, j);
            if (j < cell->include_count) {
                SEARCH_VOLUMES(cell, point, exclude, j);
                if (j >= cell->exclude_count) {
                    camera_area = cell->area;
                    camera_cell = cell->cell;
                    return;
                }
            }
        }
    }
}
