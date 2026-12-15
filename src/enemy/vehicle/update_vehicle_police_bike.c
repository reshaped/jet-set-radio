#include "enemy/police_bike/police_bike.h"

typedef PoliceBike ActiveVehicle;
#define TURN_ANGLE vehicle_turn_angle_police_bike
#define VEHICLE_STATE_COUNT POLICE_BIKE_STATE_COUNT
#define VEHICLE_STATES police_bike_states
#define UPDATE_VEHICLE update_vehicle_police_bike
#include "enemy/vehicle/vehicle_animation.inc"
