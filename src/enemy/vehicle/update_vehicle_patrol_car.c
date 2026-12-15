#include "enemy/patrol_car/patrol_car.h"

typedef PatrolCar ActiveVehicle;
#define TURN_ANGLE vehicle_turn_angle_patrol_car
#define VEHICLE_STATE_COUNT PATROL_CAR_STATE_COUNT
#define VEHICLE_STATES patrol_car_states
#define UPDATE_VEHICLE update_vehicle_patrol_car
#include "enemy/vehicle/vehicle_animation.inc"
