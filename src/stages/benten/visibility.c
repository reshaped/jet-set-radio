#include "stages/stage_cells.h"
#include "collision/volume.h"

CellLight stage3_lights[STAGE3_CELL_COUNT] = {
#include "content/stage3_lights.inc"
};

CellColorLight stage3_color_lights[STAGE3_CELL_COUNT] = {
#include "content/stage3_color_lights.inc"
};

int stage3_attract_data[STAGE3_CELL_COUNT] = {
#include "content/stage3_attract_data.inc"
};

/* each cell's list of the other cells it sees, ending at -1.
 * draw_stage3_cells draws the camera's cell and then the cells on its list.
 * change_stage3_objects spawns the objects of the same cells */
static int visible_cells[230] = {
#include "content/stage3_visible.inc"
};

#define CELL(offset) {0, &visible_cells[offset]}
CellVisibility stage3_visibility[STAGE3_CELL_COUNT] = {
    CELL(0),   CELL(1),   CELL(6),   CELL(11),  CELL(15),  CELL(20),  CELL(33),
    CELL(34),  CELL(41),  CELL(48),  CELL(54),  CELL(61),  CELL(68),  CELL(69),
    CELL(75),  CELL(78),  CELL(82),  CELL(83),  CELL(89),  CELL(93),  CELL(96),
    CELL(97),  CELL(106), CELL(113), CELL(122), CELL(127), CELL(133), CELL(141),
    CELL(150), CELL(159), CELL(165), CELL(171), CELL(175), CELL(178), CELL(182),
    CELL(183), CELL(189), CELL(194), CELL(198), CELL(203), CELL(209), CELL(212),
    CELL(216), CELL(219), CELL(223), CELL(226),
};
#undef CELL

static CellQuad quads[40] = {
#include "content/stage3_quad_data.inc"
};

CellQuad *stage3_quads[] = {
    &quads[0],  &quads[1],  &quads[2],  &quads[3],  &quads[4],  &quads[5],
    &quads[6],  &quads[7],  &quads[8],  &quads[9],  &quads[10], &quads[11],
    &quads[12], &quads[13], &quads[14], &quads[15], &quads[16], &quads[17],
    &quads[18], &quads[19], &quads[20], &quads[21], &quads[22], &quads[23],
    &quads[24], &quads[25], &quads[26], &quads[27], &quads[28], &quads[29],
    &quads[30], &quads[31], &quads[32], &quads[33], &quads[34], &quads[35],
    &quads[36], &quads[37], &quads[38], &quads[39], 0,
};

StageAreaCounts stage3_area_cell_counts = {{6, 6, 4, 4, 14, 12}};

ConvexVolume stage3_cube = {{
#include "content/stage3_cube.inc"
}};
Vec3 stage3_cube_origin = {0};

StagePlane stage3_plane_0 = {
#include "content/stage3_plane_0.inc"
};

StagePlane stage3_plane_1 = {
#include "content/stage3_plane_1.inc"
};

StagePlane stage3_plane_2 = {
#include "content/stage3_plane_2.inc"
};

StagePlane stage3_plane_3 = {
#include "content/stage3_plane_3.inc"
};
