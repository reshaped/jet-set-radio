#include "stages/collision.h"
#include "collision/query.h"

Vec3 *stage2_contact;
/* update_stage2_sound counts its ticks here. a sound starts only when the
 * count is a whole number of seconds */
unsigned stage2_sound_timer;
CollisionGroup *stage2_extra_groups[45];
/* nothing reads stage2_extra_hits */
Hit *stage2_extra_hits;
