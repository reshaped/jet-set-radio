#include "enemy/patrol_car/patrol_car.h"

typedef PatrolCar ActiveVehicle;
#define REAR_OFFSETS patrol_car_rear_offsets
#define REGISTER_REAR register_rear_contacts_patrol_car
#include "enemy/vehicle/register_rear_contacts.inc"
