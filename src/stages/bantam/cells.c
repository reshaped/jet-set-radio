/* each table holds every cell's row of placements in stage_buffer, or null
 * for a cell with none */
#include "archives/buffers.h"
#include "stages/placements.h"
#include "stages/draw.h"
#include "task/task.h"

Placement *stage5_group0_cells[71] = {
#include "content/stage5_group0_cells.inc"
};

Placement *stage5_group1_cells[71] = {
#include "content/stage5_group1_cells.inc"
};

TaskPlacement *stage5_group2_cells[71] = {
#include "content/stage5_group2_cells.inc"
};

Placement *stage5_group3_cells[71] = {
#include "content/stage5_group3_cells.inc"
};

TaskPlacement *stage5_group4_cells[71] = {
#include "content/stage5_group4_cells.inc"
};
