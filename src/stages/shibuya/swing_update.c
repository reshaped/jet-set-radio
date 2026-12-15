#include "stages/shibuya/hit_prop.h"

typedef Stage1Swing ActiveProp;
#define KEY_MOTION
#define UPDATE update_stage1_swing
#define PREPARE prepare_stage1_swing
#define PROP_AXIS stage1_swing_axis
#define SOUND_BANK BANK_SKATER
#define RETURN_DISTANCE_SQ 40000.0F
#include "stages/swing_update.inc"
