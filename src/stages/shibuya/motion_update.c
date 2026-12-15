#include "stages/shibuya/motion_prop.h"

typedef Stage1MotionProp ActiveProp;
#define UPDATE update_stage1_motion_prop
#define PREPARE prepare_stage1_motion_prop
#define SOUND_BANK(p) 17
#include "stages/prop_animation.inc"
