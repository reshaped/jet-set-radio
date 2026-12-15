#include "collision/geometry.h"

/* update_stage1_area_switch reads this plane when the stage reference
 * enters cell 1 of camera area 1. on the plane's positive side,
 * release_area_textures frees areas 2 and 3, and load_area_textures loads
 * area 1 */
Plane stage1_area_plane = {
#include "content/stage1_area_plane.inc"
};
