#include "enemy/sedan/sedan.h"

typedef Sedan ActiveVehicle;
#define TURN_ANGLE vehicle_turn_angle_sedan
#define VEHICLE_STATE_COUNT SEDAN_STATE_COUNT
#define VEHICLE_STATES sedan_states
#define UPDATE_VEHICLE update_vehicle_sedan
#include "enemy/vehicle/vehicle_animation.inc"
