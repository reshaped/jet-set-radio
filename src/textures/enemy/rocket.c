#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/enemy.h"

#define IMAGE(offset) (enemy_buffer + (offset))

DEFINE_LIST(rocket_set_000, 1) = {IMAGE(0x000000)};
DEFINE_LIST(rocket_set_001, 1) = {IMAGE(0x000000)};
DEFINE_LIST(rocket_set_002, 1) = {IMAGE(0x000000)};
DEFINE_LIST(rocket_set_003, 1) = {IMAGE(0x000000)};
DEFINE_LIST(rocket_set_004, 1) = {IMAGE(0x005d80)};
DEFINE_LIST(rocket_set_005, 1) = {IMAGE(0x005d80)};

TextureBinding rocket_textures[] = {BIND_LIST(rocket_set_000),
                                    BIND_LIST(rocket_set_001),
                                    BIND_LIST(rocket_set_002),
                                    BIND_LIST(rocket_set_003),
                                    BIND_LIST(rocket_set_004),
                                    BIND_LIST(rocket_set_005),
                                    {0, 0}};
