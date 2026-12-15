#include "stages/kogane/bounce.h"

typedef Stage2Bounce ActiveProp;
typedef Stage2BounceCommand PropCommandData;
#define PREPARE prepare_stage2_bounce
#define CALLBACK(name) name##_stage2_bounce_command
/* the prop takes hits while it rests and the task queue isn't busy */
#define CHECK_BODY(distance) (!queue_busy)
#define SPHERE_MASK 1
#define DRAW_DISTANCE_SQ PROP_DRAW_DISTANCE_SQ
#include "stages/prepare_bounce.inc"
