#include "stages/placements.h"

#define TRIGGER_CREATE create_proximity_prop
#define TRIGGER_INIT init_proximity_prop
#define TRIGGER_UPDATE update_proximity_prop
#define TRIGGER_DRAW draw_proximity_prop
#define TRIGGER_DESTROY destroy_proximity_prop
#include "stages/benten/trigger_init.inc"
