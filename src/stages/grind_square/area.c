/* Grind Square has one area, which holds every cell. its finish clears the
 * area without stopping it, so it defines no STOP_AREAS */
#define SETUP_AREAS init_stage6_areas
#define CLEAR_AREAS clear_stage6_areas
#define UPDATE_AREAS update_stage6_areas
#include "stages/area_effects.inc"
