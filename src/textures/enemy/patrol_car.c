#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/enemy.h"

#define IMAGE(offset) (enemy_buffer + (offset))

DEFINE_LIST(patrol_car_set_000, 1) = {IMAGE(0x000000)};
DEFINE_LIST(patrol_car_set_001, 1) = {IMAGE(0x000000)};
DEFINE_LIST(patrol_car_set_002, 1) = {IMAGE(0x000000)};
DEFINE_LIST(patrol_car_set_003, 2) = {IMAGE(0x000d80), IMAGE(0x006b00)};
DEFINE_LIST(patrol_car_set_004, 2) = {IMAGE(0x000d80), IMAGE(0x006b00)};
DEFINE_LIST(patrol_car_set_005, 2) = {IMAGE(0x007880), IMAGE(0x006b00)};
DEFINE_LIST(patrol_car_set_006, 1) = {IMAGE(0x00d600)};
DEFINE_LIST(patrol_car_set_007, 1) = {IMAGE(0x00d600)};
DEFINE_LIST(patrol_car_set_008, 2) = {IMAGE(0x007880), IMAGE(0x006b00)};

TextureBinding patrol_car_textures[] = {
    BIND_LIST(patrol_car_set_000), BIND_LIST(patrol_car_set_001),
    BIND_LIST(patrol_car_set_002), BIND_LIST(patrol_car_set_003),
    BIND_LIST(patrol_car_set_004), BIND_LIST(patrol_car_set_005),
    BIND_LIST(patrol_car_set_006), BIND_LIST(patrol_car_set_007),
    BIND_LIST(patrol_car_set_008), {0, 0}};
