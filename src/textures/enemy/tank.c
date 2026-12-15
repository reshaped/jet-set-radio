#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/enemy.h"

#define IMAGE(offset) (enemy_buffer + (offset))

DEFINE_LIST(tank_set_000, 2) = {IMAGE(0x000000), IMAGE(0x005d80)};
DEFINE_LIST(tank_set_001, 1) = {IMAGE(0x00bb00)};
DEFINE_LIST(tank_set_002, 1) = {IMAGE(0x00bb00)};
DEFINE_LIST(tank_set_003, 2) = {IMAGE(0x000000), IMAGE(0x005d80)};
DEFINE_LIST(tank_set_004, 2) = {IMAGE(0x011880), IMAGE(0x0120a0)};
DEFINE_LIST(tank_set_005, 1) = {IMAGE(0x0138c0)};

TextureBinding tank_textures[] = {BIND_LIST(tank_set_000),
                                  BIND_LIST(tank_set_001),
                                  BIND_LIST(tank_set_002),
                                  BIND_LIST(tank_set_003),
                                  BIND_LIST(tank_set_004),
                                  BIND_LIST(tank_set_005),
                                  {0, 0}};
