#include "stages/collision.h"
#include "stages/models.h"
#include "sound/playback.h"

SoundEffect *stage1_collision_sound;
CollisionGroup *stage1_extra_groups[41];
Vec3 stage1_collision_position;
/* nothing reads stage1_extra_hits */
Hit *stage1_extra_hits, *stage1_collision_hits;
