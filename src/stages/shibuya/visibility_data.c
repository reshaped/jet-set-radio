#include "stages/shibuya/district.h"
#include "stages/stage_cells.h"
#include "collision/regions.h"

int stage1_attract_data[STAGE1_CELL_COUNT] = {
#include "content/stage1_attract_data.inc"
};

static int visible_cells[462] = {
#include "content/stage1_visible.inc"
};

#define CELL(offset) {0, &visible_cells[offset]}
CellVisibility stage1_visibility[STAGE1_CELL_COUNT] = {
    CELL(0),   CELL(1),   CELL(11),  CELL(21),  CELL(25),  CELL(29),  CELL(41),
    CELL(48),  CELL(57),  CELL(64),  CELL(73),  CELL(83),  CELL(92),  CELL(97),
    CELL(98),  CELL(108), CELL(115), CELL(121), CELL(127), CELL(133), CELL(141),
    CELL(142), CELL(148), CELL(149), CELL(157), CELL(164), CELL(170), CELL(176),
    CELL(182), CELL(188), CELL(189), CELL(198), CELL(208), CELL(224), CELL(237),
    CELL(250), CELL(261), CELL(275), CELL(291), CELL(305), CELL(319), CELL(333),
    CELL(347), CELL(362), CELL(375), CELL(388), CELL(396), CELL(397), CELL(398),
    CELL(410), CELL(411), CELL(412), CELL(416), CELL(421), CELL(426), CELL(427),
    CELL(433), CELL(436), CELL(444), CELL(452), CELL(454), CELL(460), CELL(461),
};
#undef CELL

static CellQuad quads[5] = {
#include "content/stage1_quad_data.inc"
};

CellQuad *stage1_quads[] = {
    &quads[0], &quads[1], &quads[2], &quads[3], &quads[4], 0,
};

StagePlane stage1_plane_0 = {
#include "content/stage1_plane_0.inc"
};

StagePlane stage1_plane_1 = {
#include "content/stage1_plane_1.inc"
};

StagePlane stage1_plane_2 = {
#include "content/stage1_plane_2.inc"
};

StagePlane stage1_plane_3 = {
#include "content/stage1_plane_3.inc"
};

CellLight stage1_lights[STAGE1_CELL_COUNT] = {
#include "content/stage1_lights.inc"
};

CellColorLight stage1_color_lights[STAGE1_CELL_COUNT] = {
#include "content/stage1_color_lights.inc"
};

static TriggerRegion regions[1] = {
#include "content/stage1_region_data.inc"
};

RegionList stage1_regions = {regions, sizeof regions / sizeof regions[0]};

StageAreaCounts stage1_area_cell_counts = {{5, 17, 7, 22, 0, 12}};

/* update_stage1_sound plays sound 1 of BANK_STAGE_VOICE at
 * stage1_sound_position_a, and sound 3 at stage1_sound_position_b */
Vec3 stage1_sound_position_a = {1000.0F, 3.5F, 1426.0F};
Vec3 stage1_sound_position_b = {-175.0F, 140.0F, -284.0F};
int stage1_sound_reserved = 1;
