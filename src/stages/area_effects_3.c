#define SETUP_AREAS init_stage3_areas
#define STOP_AREAS stop_stage3_areas
#define CLEAR_AREAS clear_stage3_areas
#define UPDATE_AREAS update_stage3_areas
#include "stages/area_effects.inc"

/* this stage switches among areas 0 to 4. USE_FIVE is USE_AREA with e, a
 * fourth area to stop */
#define USE_FIVE(a, b, c, d, e)                                                \
    USE_AREA(a, b, c, d);                                                      \
    fourth = (e)
#define APPLY_FIVE(stop, start)                                                \
    stop(task, first);                                                         \
    stop(task, second);                                                        \
    stop(task, third);                                                         \
    stop(task, fourth);                                                        \
    start(task, active)

void switch_stage3_area(Task *task, unsigned quad, int result)
{
    unsigned active, first, second, third, fourth;
    switch (quad) {
    case 33:
        if (result & QUAD_FORWARD) {
            USE_FIVE(1, 0, 2, 3, 4);
        } else {
            USE_FIVE(0, 1, 2, 3, 4);
        }
        break;
    case 34:
        if (result & QUAD_FORWARD) {
            USE_FIVE(2, 0, 1, 3, 4);
        } else {
            USE_FIVE(0, 1, 2, 3, 4);
        }
        break;
    case 35:
        if (result & QUAD_FORWARD) {
            USE_FIVE(3, 0, 1, 2, 4);
        } else {
            USE_FIVE(0, 1, 2, 3, 4);
        }
        break;
    case 36:
        if (result & QUAD_FORWARD) {
            USE_FIVE(4, 0, 1, 2, 3);
        } else {
            USE_FIVE(0, 1, 2, 3, 4);
        }
        break;
    case 37:
        if (result & QUAD_FORWARD) {
            USE_FIVE(4, 0, 1, 2, 3);
        } else {
            USE_FIVE(1, 0, 2, 3, 4);
        }
        break;
    case 38:
        if (result & QUAD_FORWARD) {
            USE_FIVE(3, 0, 1, 2, 4);
        } else {
            USE_FIVE(2, 0, 1, 3, 4);
        }
        break;
    case 39:
        if (result & QUAD_FORWARD) {
            USE_FIVE(4, 0, 1, 2, 3);
        } else {
            USE_FIVE(2, 0, 1, 3, 4);
        }
        break;
    default:
        return;
    }
    APPLY_FIVE(stop_object_area, start_object_area);
    APPLY_FIVE(stop_spray_area, start_spray_area);
    APPLY_FIVE(stop_health_area, start_health_area);
    APPLY_FIVE(stop_graffiti_area, start_graffiti_area);
}
