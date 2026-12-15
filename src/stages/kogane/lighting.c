#include "stages/stage_cells.h"

CellLight stage2_lights[STAGE2_CELL_COUNT] = {
#include "content/stage2_lights.inc"
};

CellColorLight stage2_color_lights[STAGE2_CELL_COUNT] = {
#include "content/stage2_color_lights.inc"
};

/* how many cells each camera area holds. the areas take the stage's cell
 * numbers in order, so the counts sum to STAGE2_CELL_COUNT */
StageAreaCounts stage2_area_cell_counts = {{48, 14, 19, 17, 0, 16}};

Vec3 stage2_sound_position = {403.0F, 638.0F, 1662.0F};
int stage2_lighting_reserved[1] = {0};
