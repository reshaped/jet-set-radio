#include "enemy/fire_squad/trail.h"

#define TRAIL_TYPE FireSquadTrail
#define DRAW_TRAIL draw_fire_squad_member_trail
#define TRAIL_MODELS fire_squad_part_models
#define TIP_MODELS fire_squad_tip_models
#define TRAIL_TEXTURE fire_squad_part_texture
#define TRAIL_SPHERE fire_squad_sphere
#define TRAIL_MATERIAL fire_squad_material
#define TRAIL_SCALE trail->rates[1]
#define TRAIL_GROWTH trail->rates[1]
#include "effect/trail_draw.inc"
