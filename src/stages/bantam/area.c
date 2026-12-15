/* area_effects.inc writes a stop function only where STOP_AREAS names one.
 * Bantam Street names none, so finish_bantam_stage clears its areas instead */
#define SETUP_AREAS init_stage5_areas
#define CLEAR_AREAS clear_stage5_areas
#define UPDATE_AREAS update_stage5_areas
#include "stages/area_effects.inc"
