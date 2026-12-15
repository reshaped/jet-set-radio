#include "enemy/fire_squad/trail.h"

#define TRAIL_TYPE FireSquadTrail
#define STEP_TRAIL advance_fire_squad_member_trail
#define TRAIL_SAMPLES FIRE_SQUAD_SAMPLES
#define TRAIL_VARIABLE_RATE
#define TRAIL_GROWTH trail->rates[1]
#include "effect/trail_step.inc"
