#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/enemy.h"

#define IMAGE(offset) (enemy_buffer + (offset))

DEFINE_LIST(helicopter_set_000, 1) = {IMAGE(0x000000)};
DEFINE_LIST(helicopter_set_001, 1) = {IMAGE(0x000000)};
DEFINE_LIST(helicopter_set_002, 1) = {IMAGE(0x000000)};
DEFINE_LIST(helicopter_set_003, 2) = {IMAGE(0x0000a0), IMAGE(0x005e20)};
DEFINE_LIST(helicopter_set_004, 1) = {IMAGE(0x005e20)};
DEFINE_LIST(helicopter_set_005, 1) = {IMAGE(0x006ba0)};
DEFINE_LIST(helicopter_set_006, 1) = {IMAGE(0x0000a0)};
DEFINE_LIST(helicopter_set_007, 1) = {IMAGE(0x0073c0)};
DEFINE_LIST(helicopter_set_008, 1) = {IMAGE(0x0073c0)};
DEFINE_LIST(helicopter_set_009, 1) = {IMAGE(0x0000a0)};

TextureBinding helicopter_textures[] = {BIND_LIST(helicopter_set_000),
                                        BIND_LIST(helicopter_set_001),
                                        BIND_LIST(helicopter_set_002),
                                        BIND_LIST(helicopter_set_003),
                                        BIND_LIST(helicopter_set_004),
                                        BIND_LIST(helicopter_set_005),
                                        BIND_LIST(helicopter_set_006),
                                        BIND_LIST(helicopter_set_007),
                                        BIND_LIST(helicopter_set_008),
                                        BIND_LIST(helicopter_set_009),
                                        {0, 0}};
