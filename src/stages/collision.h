#ifndef JGR_STAGES_COLLISION_H
#define JGR_STAGES_COLLISION_H

#include "collision/model.h"
#include "sound/playback.h"

/* a hit that the previous pass left in stage1_collision_hits starts a sound,
 * unless one is playing. stage1_collision_position is passed to play_effect,
 * which ignores it */
extern SoundEffect *stage1_collision_sound;
extern CollisionGroup *stage1_extra_groups[41];
extern Vec3 stage1_collision_position;
extern Hit *stage1_extra_hits, *stage1_collision_hits;

/* check_respawn_volumes points stage2_contact at a copy of a skater's
 * position inside a volume update_stage2_volumes registered. the next
 * update_stage2_volumes starts an area effect there and clears it */
extern Vec3 *stage2_contact;
extern unsigned stage2_sound_timer;
extern CollisionGroup *stage2_extra_groups[45];
extern Hit *stage2_extra_hits;

/* init_stage3_collision builds a group for each model in
 * stage3_extra_collision. every pass registers them all into
 * stage3_collision_hits */
extern CollisionGroup *stage3_extra_groups[10];
extern Hit *stage3_collision_hits;

#endif
