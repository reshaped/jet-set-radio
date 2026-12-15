#include "stages/collision.h"
#include "collision/query.h"

CollisionGroup *stage3_extra_groups[10];
/* the hit list every group in stage3_extra_groups registers with. nothing
 * reads it */
Hit *stage3_collision_hits;
