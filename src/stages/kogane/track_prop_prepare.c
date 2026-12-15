#include "stages/kogane/track_prop.h"

typedef TrackProp ActiveProp;
typedef TrackCommand PropCommandData;
#define PREPARE prepare_stage2_track_prop
#define CALLBACK(name) name##_stage2_track_command
#define CHECK_BODY(distance) ((distance) < PROP_HIT_DISTANCE_SQ)
#define SPHERE_MASK 1
#define DRAW_DISTANCE_SQ PROP_DRAW_DISTANCE_SQ
#include "stages/prepare_bounce.inc"
