/* the two-way prop, with a collision body rather than a group. the skater's
 * hit starts its motion whichever way the stage velocity crosses its local X
 * axis. that way sets the sign of its Z scale */
#define CREATE create_two_way_prop
#define PROP(name) name##_two_way_prop
#define TWO_WAY 1
#define GROUP_COLLISION 0
#include "stages/directional_prop.inc"
