#ifndef JGR_STAGE_OBJECT_MODELS_H
#define JGR_STAGE_OBJECT_MODELS_H

#include "stages/models.h"

/* the tables a district binds before it spawns placements. a factory's
 * task init reads the entries at its placement's model ID */
extern Model **stage_object_models, **stage_object_lod_models;
extern TextureList **stage_object_textures, **stage_object_lod_textures;

/* stage_object_collision is bound and read alike.
 * stage_object_lod_distance_squared is the squared camera distance past which a
 * prop draws its lod model */
extern CollisionModel **stage_object_collision;
extern float stage_object_lod_distance_squared;

/* Benten binds its group 3 alt models here, and nothing reads them */
extern Model **stage_object_alt_models;

#endif
