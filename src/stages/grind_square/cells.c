/* each table holds each cell's row of placements in stage_buffer, or null
 * for a cell without a row */
#include "archives/buffers.h"
#include "stages/models.h"
#include "stages/placements.h"
#include "stages/stage_cells.h"

Placement *stage6_group0_cells[STAGE6_CELL_COUNT] = {
#include "content/stage6_group0_cells.inc"
};

Placement *stage6_group1_cells[STAGE6_CELL_COUNT] = {
#include "content/stage6_group1_cells.inc"
};

TaskPlacement *stage6_group2_cells[STAGE6_CELL_COUNT] = {
#include "content/stage6_group2_cells.inc"
};

Placement *stage6_unused_cells[STAGE6_CELL_COUNT] = {
#include "content/stage6_unused_cells.inc"
};

TaskPlacement *stage6_group3_cells[STAGE6_CELL_COUNT] = {
#include "content/stage6_group3_cells.inc"
};
