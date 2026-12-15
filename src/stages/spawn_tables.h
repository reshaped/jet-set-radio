#ifndef JGR_SPAWN_TABLES_H
#define JGR_SPAWN_TABLES_H

#include "stages/spawn.h"
#include "stages/maps.h"

/* Benten's spawn tables. a spawn's motion indexes the motions, and its model
 * every other table */
extern Model *stage3_group6_models[12], *stage3_group6_alt_models[12];
extern KeyMotion *stage3_group6_motions[4];
extern TextureList *stage3_group6_textures[12];
extern CollisionModel *stage3_group6_collision[12],
    *stage3_group6_alt_collision[12];
extern FollowShape *stage3_group6_volumes[12];
extern signed char stage3_group6_sounds[12];

/* Bantam Street's, indexed the same way */
extern Model *stage5_group5_models[16], *stage5_group5_alt_models[16];
extern KeyMotion *stage5_group5_motions[2];
extern TextureList *stage5_group5_textures[16];
extern CollisionModel *stage5_group5_collision[16],
    *stage5_group5_alt_collision[16];
extern FollowShape *stage5_group5_volumes[16];
extern signed char stage5_group5_sounds[16];

/* Grind Square's, indexed the same way. every motion and volume is null */
extern Model *stage6_group4_models[16], *stage6_group4_alt_models[16];
extern KeyMotion *stage6_group4_motions[16];
extern TextureList *stage6_group4_textures[16];
extern CollisionModel *stage6_group4_collision[16],
    *stage6_group4_alt_collision[16];
extern FollowShape *stage6_group4_volumes[16];
extern signed char stage6_group4_sounds[16];

#endif
