#include "stages/kogane/tilt.h"

typedef TiltProp ActiveProp;
typedef TiltCommand PropCommandData;
#define PREPARE prepare_tilt_prop
#define CALLBACK(name) name##_tilt_command
#define TILT_PROP
#define BODY_DISTANCE_SQ PROP_HIT_DISTANCE_SQ
#define DRAW_DISTANCE_SQ PROP_DRAW_DISTANCE_SQ
#include "stages/prepare_bounce.inc"
