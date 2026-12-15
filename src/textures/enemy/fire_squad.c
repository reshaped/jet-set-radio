#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/enemy.h"

#define IMAGE(offset) (enemy_buffer + (offset))

DEFINE_LIST(fire_squad_set_000, 1) = {IMAGE(0x000000)};
DEFINE_LIST(fire_squad_set_001, 1) = {IMAGE(0x000000)};
DEFINE_LIST(fire_squad_set_002, 8) = {
    IMAGE(0x001820), IMAGE(0x003040), IMAGE(0x004860), IMAGE(0x006080),
    IMAGE(0x000000), IMAGE(0x0078a0), IMAGE(0x0090c0), IMAGE(0x00a8e0),
};
DEFINE_LIST(fire_squad_set_003, 1) = {IMAGE(0x001820)};
DEFINE_LIST(fire_squad_set_004, 1) = {IMAGE(0x006080)};
DEFINE_LIST(fire_squad_set_005, 1) = {IMAGE(0x000000)};
DEFINE_LIST(fire_squad_set_006, 1) = {IMAGE(0x001820)};
DEFINE_LIST(fire_squad_set_007, 1) = {IMAGE(0x000000)};
DEFINE_LIST(fire_squad_set_008, 1) = {IMAGE(0x001820)};
DEFINE_LIST(fire_squad_set_009, 1) = {IMAGE(0x00c100)};
DEFINE_LIST(fire_squad_set_010, 1) = {IMAGE(0x00c100)};
DEFINE_LIST(fire_squad_set_011, 1) = {IMAGE(0x00c100)};
DEFINE_LIST(fire_squad_set_012, 1) = {IMAGE(0x00c100)};

TextureBinding fire_squad_textures[] = {
    BIND_LIST(fire_squad_set_000), BIND_LIST(fire_squad_set_001),
    BIND_LIST(fire_squad_set_002), BIND_LIST(fire_squad_set_003),
    BIND_LIST(fire_squad_set_004), BIND_LIST(fire_squad_set_005),
    BIND_LIST(fire_squad_set_006), BIND_LIST(fire_squad_set_007),
    BIND_LIST(fire_squad_set_008), BIND_LIST(fire_squad_set_009),
    BIND_LIST(fire_squad_set_010), BIND_LIST(fire_squad_set_011),
    BIND_LIST(fire_squad_set_012), {0, 0}};
