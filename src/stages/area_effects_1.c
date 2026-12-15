#define SETUP_AREAS init_stage1_areas
#define STOP_AREAS stop_stage1_areas
#define CLEAR_AREAS clear_stage1_areas
#define UPDATE_AREAS update_stage1_areas
#include "stages/area_effects.inc"

void switch_stage1_area(Task *task, unsigned quad, unsigned result)
{
    unsigned active, first, second, third;
    switch (quad) {
    case 0:
        if (result & QUAD_FORWARD) {
            USE_AREA(1, 0, 2, 3);
        } else {
            USE_AREA(0, 1, 2, 3);
        }
        break;
    case 1:
        if (result & QUAD_FORWARD) {
            USE_AREA(0, 1, 2, 3);
        } else {
            USE_AREA(2, 0, 1, 3);
        }
        break;
    case 2:
        if (result & QUAD_FORWARD) {
            USE_AREA(0, 1, 2, 3);
        } else {
            USE_AREA(3, 0, 1, 2);
        }
        break;
    case 3:
        if (result & QUAD_FORWARD) {
            USE_AREA(1, 0, 2, 3);
        } else {
            USE_AREA(3, 0, 1, 2);
        }
        break;
    case 4:
        if (result & QUAD_FORWARD) {
            USE_AREA(2, 0, 1, 3);
        } else {
            USE_AREA(3, 0, 1, 2);
        }
        break;
    default:
        return;
    }
    SWITCH_AREAS();
}
