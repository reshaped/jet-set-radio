#include "stages/shibuya/hit_prop.h"
#include "stages/kogane/swing.h"

typedef SwingProp ActiveProp;
#define UPDATE update_swing_prop
#define PREPARE prepare_swing_prop
#define PROP_AXIS swing_prop_turn_axis
#define SOUND_BANK 16
/* a held prop swings back once the stage reference is 65 units away */
#define RETURN_DISTANCE_SQ 4225.0F
#include "stages/swing_update.inc"
