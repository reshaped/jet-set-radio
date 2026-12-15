#define SETUP_AREAS init_stage2_areas
#define STOP_AREAS stop_stage2_areas
#define CLEAR_AREAS clear_stage2_areas
#define UPDATE_AREAS update_stage2_areas
#include "stages/area_effects.inc"

void switch_stage2_area(Task *task, int cell, int old)
{
    unsigned active, first, second, third;
    if (cell == 102 && old == 103) {
        USE_AREA(0, 1, 2, 3);
    } else if (cell == 87) {
        USE_AREA(0, 1, 2, 3);
    } else if (cell == 106) {
        USE_AREA(1, 0, 2, 3);
    } else if (cell == 105 && old == 104) {
        USE_AREA(1, 0, 2, 3);
    } else if (cell == 103 && old == 102) {
        USE_AREA(1, 0, 2, 3);
    } else if (cell == 109 && old == 108) {
        USE_AREA(1, 0, 2, 3);
    } else if (cell == 98) {
        USE_AREA(1, 0, 2, 3);
    } else if (cell == 104 && old == 105) {
        USE_AREA(2, 0, 1, 3);
    } else if (cell == 112 && old == 113) {
        USE_AREA(2, 0, 1, 3);
    } else if (cell == 113 && old == 112) {
        USE_AREA(3, 0, 1, 2);
    } else if (cell == 108 && old == 109) {
        USE_AREA(3, 0, 1, 2);
    } else {
        return;
    }
    SWITCH_AREAS();
}
