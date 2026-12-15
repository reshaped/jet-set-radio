#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/enemy.h"

#define IMAGE(offset) (enemy_buffer + (offset))

DEFINE_LIST(police_bike_set_000, 2) = {IMAGE(0x000000), IMAGE(0x005d80)};
DEFINE_LIST(police_bike_set_001, 1) = {IMAGE(0x006b00)};
DEFINE_LIST(police_bike_set_002, 1) = {IMAGE(0x006b00)};
DEFINE_LIST(police_bike_set_003, 1) = {IMAGE(0x006b00)};
DEFINE_LIST(police_bike_set_004, 1) = {IMAGE(0x007880)};
DEFINE_LIST(police_bike_set_005, 1) = {IMAGE(0x007880)};
DEFINE_LIST(police_bike_set_006, 2) = {IMAGE(0x000000), IMAGE(0x005d80)};

TextureBinding police_bike_textures[] = {
    BIND_LIST(police_bike_set_000), BIND_LIST(police_bike_set_001),
    BIND_LIST(police_bike_set_002), BIND_LIST(police_bike_set_003),
    BIND_LIST(police_bike_set_004), BIND_LIST(police_bike_set_005),
    BIND_LIST(police_bike_set_006), {0, 0}};
