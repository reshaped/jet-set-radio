/* Kogane's one-way prop. the skater's hit starts its motion only while the
 * skater moves one way across its local X axis */
#define CREATE create_one_way_prop
#define PROP(name) name##_one_way_prop
#define TWO_WAY 0
#define GROUP_COLLISION 0
#include "stages/directional_prop.inc"
