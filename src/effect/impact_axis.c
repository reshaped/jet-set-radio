#include "motion/vec3.h"

/* update_impact_prop turns this axis by the prop's yaw. the sign of the
 * stage velocity's cross product with the result picks the way the prop
 * spins */
#pragma aligndata8(impact_axis)
Vec3 impact_axis = {-1, 0, 0};
