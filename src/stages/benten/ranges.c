#include "stages/stage_cells.h"
#include "stages/view.h"

/* draw_stage3_group0, _2 and _4 skip a placement whose X and Z fail its
 * cell's test. a null entry skips no placement */
RangeTest stage3_cell_range[STAGE3_CELL_COUNT] = {
    0,
    in_range_c,
    in_range_c,
    in_range_c,
    in_range_c,
    in_range_c,
    0,
    in_range_a,
    in_range_a,
    in_range_a,
    in_range_a,
    in_range_a,
    0,
    in_range_c,
    stage_in_range,
    stage_in_range,
    0,
    stage_in_range,
    stage_in_range,
    stage_in_range,
    stage_in_range,
    stage_in_range,
    stage_in_range,
    stage_in_range,
    stage_in_range,
    stage_in_range,
    stage_in_range,
    stage_in_range,
    stage_in_range,
    stage_in_range,
    stage_in_range,
    stage_in_range,
    in_range_a,
    stage_in_range,
    0,
    0,
    0,
    in_range_a,
    in_range_a,
    in_range_a,
    in_range_a,
    in_range_a,
    in_range_a,
    stage_in_range,
    stage_in_range,
    stage_in_range,
};

/* draw_stage3_group0, _1, _2 and _4 pass a cell's entry to
 * draw_visible_tree_easy or _scaled as their depth limit. sphere_visible
 * compares it to a camera-space depth, not to a squared distance */
float stage3_cell_draw_distance_sq[STAGE3_CELL_COUNT] = {
#include "content/stage3_cell_draw_distance_sq.inc"
};

/* draw_stage3_group0 draws a placement's LOD model once its squared
 * distance from the camera reaches its cell's entry */
float stage3_cell_lod_distance_sq[STAGE3_CELL_COUNT] = {
#include "content/stage3_cell_lod_distance_sq.inc"
};
