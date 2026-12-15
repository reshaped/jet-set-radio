#include "stages/animated_prop.h"

typedef AnimatedProp ActiveProp;
#define UPDATE update_animated_prop
#define PREPARE prepare_animated_prop
#define SOUND_BANK(p) ((p)->sound_bank)
#include "stages/prop_animation.inc"
