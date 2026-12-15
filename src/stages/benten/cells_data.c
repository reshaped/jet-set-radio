#include "archives/buffers.h"
#include "stages/models.h"
#include "stages/placements.h"

Placement *stage3_group0_cells[STAGE3_CELL_COUNT] = {
#include "content/stage3_group0_cells.inc"
};

Placement *stage3_group1_cells[STAGE3_CELL_COUNT] = {
#include "content/stage3_group1_cells.inc"
};

Stage3Placement *stage3_group2_cells[STAGE3_CELL_COUNT] = {
#include "content/stage3_group2_cells.inc"
};

Stage3Placement **stage3_group3_cells[STAGE3_CELL_COUNT] = {
#include "content/stage3_group3_cells.inc"
};

Stage3Placement *stage3_group4_cells[STAGE3_CELL_COUNT] = {
#include "content/stage3_group4_cells.inc"
};

Stage3Placement **stage3_group5_cells[STAGE3_CELL_COUNT] = {
#include "content/stage3_group5_cells.inc"
};
