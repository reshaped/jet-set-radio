#include "enemy/sedan/sedan.h"

typedef Sedan ActiveVehicle;
#define REAR_OFFSETS sedan_rear_offsets
#define REGISTER_REAR register_rear_contacts_sedan
#include "enemy/vehicle/register_rear_contacts.inc"
