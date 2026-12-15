/* the one-way prop with a collision group in place of a body. the group
 * stays registered while the motion plays, where the body registers only
 * while the prop is idle */
#define CREATE create_one_way_group_prop
#define PROP(name) name##_one_way_group_prop
#define TWO_WAY 0
#define GROUP_COLLISION 1
#include "stages/directional_prop.inc"
