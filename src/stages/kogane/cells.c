#include "archives/buffers.h"
#include "stages/stage_cells.h"
#include "stages/models.h"

CollisionModel *stage2_extra_collision[45] = {
#include "content/stage2_extra_collision.inc"
};

/* nothing reads this list */
int stage2_cell_subset[] = {102, 103, 104, 105, 0};

int stage2_attract_data[STAGE2_CELL_COUNT] = {
#include "content/stage2_attract_data.inc"
};

static int visible_cells[1813] = {
#include "content/stage2_visible.inc"
};

#define CELL(offset) {0, &visible_cells[offset]}
CellVisibility stage2_visibility[STAGE2_CELL_COUNT] = {
    CELL(0),    CELL(30),   CELL(55),   CELL(85),   CELL(111),  CELL(120),
    CELL(128),  CELL(145),  CELL(164),  CELL(174),  CELL(187),  CELL(211),
    CELL(236),  CELL(263),  CELL(292),  CELL(317),  CELL(344),  CELL(363),
    CELL(389),  CELL(415),  CELL(444),  CELL(474),  CELL(507),  CELL(542),
    CELL(555),  CELL(570),  CELL(586),  CELL(606),  CELL(614),  CELL(627),
    CELL(655),  CELL(679),  CELL(707),  CELL(735),  CELL(760),  CELL(775),
    CELL(795),  CELL(817),  CELL(840),  CELL(868),  CELL(881),  CELL(902),
    CELL(922),  CELL(948),  CELL(958),  CELL(969),  CELL(981),  CELL(993),
    CELL(1004), CELL(1013), CELL(1018), CELL(1028), CELL(1038), CELL(1045),
    CELL(1056), CELL(1070), CELL(1084), CELL(1098), CELL(1113), CELL(1123),
    CELL(1128), CELL(1139), CELL(1153), CELL(1165), CELL(1175), CELL(1188),
    CELL(1207), CELL(1225), CELL(1243), CELL(1261), CELL(1279), CELL(1297),
    CELL(1315), CELL(1333), CELL(1351), CELL(1367), CELL(1385), CELL(1402),
    CELL(1418), CELL(1434), CELL(1449), CELL(1465), CELL(1476), CELL(1488),
    CELL(1500), CELL(1515), CELL(1530), CELL(1548), CELL(1571), CELL(1582),
    CELL(1594), CELL(1610), CELL(1622), CELL(1632), CELL(1644), CELL(1657),
    CELL(1672), CELL(1685), CELL(1697), CELL(1700), CELL(1703), CELL(1713),
    CELL(1721), CELL(1724), CELL(1734), CELL(1744), CELL(1754), CELL(1756),
    CELL(1763), CELL(1769), CELL(1772), CELL(1785), CELL(1798), CELL(1805),
};
#undef CELL

/* Kogane has no quads. the list holds only the null that ends it */
CellQuad *stage2_quads[] = {0};
