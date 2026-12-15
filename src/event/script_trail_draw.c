#include "event/script_trail.h"

#define TRAIL_TYPE ScriptTrail
#define DRAW_TRAIL draw_script_trail
#define TRAIL_MODELS fire_squad_part_models
#define TIP_MODELS fire_squad_tip_models
#define TRAIL_TEXTURE fire_squad_part_texture
#define TRAIL_SPHERE script_trail_sphere
#define TRAIL_MATERIAL script_trail_material
#define TRAIL_SCALE 0.5F
#define TRAIL_GROWTH 0.05F
#include "effect/trail_draw.inc"
