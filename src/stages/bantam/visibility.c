#include "stages/stage_cells.h"

int stage5_attract_data[STAGE5_CELL_COUNT] = {0};

static int visible_cells[2002] = {
#include "content/stage5_visible.inc"
};

#define CELL(offset) {0, &visible_cells[offset]}
CellVisibility stage5_visibility[STAGE5_CELL_COUNT + 1] = {
    CELL(0),    CELL(34),   CELL(73),   CELL(113),  CELL(149),  CELL(190),
    CELL(233),  CELL(270),  CELL(312),  CELL(356),  CELL(394),  CELL(437),
    CELL(482),  CELL(517),  CELL(557),  CELL(599),  CELL(657),  CELL(703),
    CELL(751),  CELL(789),  CELL(826),  CELL(885),  CELL(936),  CELL(978),
    CELL(1039), CELL(1089), CELL(1144), CELL(1197), CELL(1260), CELL(1310),
    CELL(1360), CELL(1401), CELL(1453), CELL(1489), CELL(1528), CELL(1576),
    CELL(1605), CELL(1636), CELL(1671), CELL(1716), CELL(1760), CELL(1797),
    CELL(1837), CELL(1874), CELL(1911), CELL(1955), CELL(1956), CELL(1978),
    CELL(1979), CELL(1980), CELL(1981), CELL(1982), CELL(1983), CELL(1984),
    CELL(1985), CELL(1986), CELL(1987), CELL(1988), CELL(1989), CELL(1990),
    CELL(1991), CELL(1992), CELL(1993), CELL(1994), CELL(1995), CELL(1996),
    CELL(1997), CELL(1998), CELL(1999), CELL(2000), CELL(2001), {0, 0},
};
#undef CELL

StageAreaCounts stage5_area_cell_counts = {{STAGE5_CELL_COUNT}};

CellLight stage5_lights[STAGE5_CELL_COUNT] = {
#include "content/stage5_lights.inc"
};

CellColorLight stage5_color_lights[STAGE5_CELL_COUNT] = {
#include "content/stage5_color_lights.inc"
};
