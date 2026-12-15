#include "stages/shibuya/gate.h"
#include "stages/shibuya/hit_prop.h"

typedef Stage1Swing ActiveProp;
#define KEY_MOTION
#define UPDATE update_stage1_gate
#define PREPARE prepare_stage1_gate
#define PROP_AXIS stage1_gate_axis
#define SOUND_BANK 16
#include "stages/swing_update.inc"
