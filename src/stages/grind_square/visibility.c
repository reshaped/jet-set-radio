#include "stages/stage_cells.h"

int stage6_attract_data[STAGE6_CELL_COUNT] = {0};

static int visible_cells[4396] = {
#include "content/stage6_visible.inc"
};

#define CELL(offset) {0, &visible_cells[offset]}
CellVisibility stage6_visibility[STAGE6_CELL_COUNT] = {
    CELL(0),    CELL(81),   CELL(162),  CELL(243),  CELL(324),  CELL(345),
    CELL(367),  CELL(448),  CELL(473),  CELL(511),  CELL(553),  CELL(587),
    CELL(629),  CELL(670),  CELL(700),  CELL(744),  CELL(825),  CELL(860),
    CELL(897),  CELL(940),  CELL(969),  CELL(1050), CELL(1131), CELL(1212),
    CELL(1293), CELL(1374), CELL(1455), CELL(1536), CELL(1617), CELL(1639),
    CELL(1720), CELL(1801), CELL(1823), CELL(1904), CELL(1937), CELL(1968),
    CELL(2049), CELL(2111), CELL(2142), CELL(2177), CELL(2213), CELL(2240),
    CELL(2273), CELL(2354), CELL(2389), CELL(2423), CELL(2459), CELL(2493),
    CELL(2528), CELL(2609), CELL(2632), CELL(2713), CELL(2794), CELL(2875),
    CELL(2956), CELL(3037), CELL(3118), CELL(3143), CELL(3184), CELL(3220),
    CELL(3259), CELL(3340), CELL(3372), CELL(3453), CELL(3486), CELL(3527),
    CELL(3565), CELL(3606), CELL(3638), CELL(3666), CELL(3697), CELL(3726),
    CELL(3760), CELL(3792), CELL(3829), CELL(3910), CELL(3991), CELL(4072),
    CELL(4153), CELL(4234), CELL(4315),
};
#undef CELL

StageAreaCounts stage6_area_cell_counts = {{STAGE6_CELL_COUNT}};

CellLight stage6_lights[STAGE6_CELL_COUNT] = {
#include "content/stage6_lights.inc"
};

CellColorLight stage6_color_lights[STAGE6_CELL_COUNT] = {
#include "content/stage6_color_lights.inc"
};
