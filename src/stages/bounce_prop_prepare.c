#include "stages/bounce_prop.h"

typedef BounceProp ActiveProp;
typedef BounceCommand PropCommandData;
#define PREPARE prepare_bounce_prop
#define CALLBACK(name) name##_bounce_command
#define CHECK_BODY(distance) ((distance) < PROP_HIT_DISTANCE_SQ)
#define SPHERE_MASK 3
#ifdef NONMATCHING
#define REUSE_PLACEMENT
#endif
#define DRAW_DISTANCE_SQ 10000.0F
#include "stages/prepare_bounce.inc"
