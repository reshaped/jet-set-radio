#include "stages/view.h"
#include "stages/stage_cells.h"
#include "stages/cell_search.h"

int stage_start_area, stage_start_cell;

#pragma opt_propagation off
void select_start_cell(CameraMap *map)
{
    unsigned base, i, j;
    CameraCell *cell;
    Vec3 *point;

    if (map) {
        point = get_stage_reference();
        for (i = 0, base = 0; i < map->count; base += sizeof(CameraCell), ++i) {
            cell = (CameraCell *)((char *)map->cells + base);
            if (!in_bounds(point, &cell->bounds)) {
                continue;
            }
            SEARCH_VOLUMES(cell, point, include, j);
            if (j < cell->include_count) {
                SEARCH_VOLUMES(cell, point, exclude, j);
                if (j >= cell->exclude_count) {
                    stage_start_area = cell->area;
                    stage_start_cell = cell->cell;
                    return;
                }
            }
        }
    }
}
