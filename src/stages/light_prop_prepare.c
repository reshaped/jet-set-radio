#include "stages/light_prop.h"

typedef LightProp ActiveProp;
typedef LightCommand PropCommandData;
#define PREPARE prepare_light_prop
#define CALLBACK(name) name##_light_command
#define SINGLE_MODEL
#define DRAW_DISTANCE_SQ PROP_DRAW_DISTANCE_SQ
#define CHECK_BODY(distance) ((distance) < PROP_HIT_DISTANCE_SQ)
#define SPHERE_MASK 1
#include "stages/prepare_bounce.inc"
