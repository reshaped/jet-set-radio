#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/enemy.h"

#define IMAGE(offset) (enemy_buffer + (offset))

DEFINE_LIST(love_shockers_set_000, 3) = {IMAGE(0x000000), IMAGE(0x004820),
                                         IMAGE(0x004a40)};
DEFINE_LIST(love_shockers_set_001, 1) = {IMAGE(0x005260)};
DEFINE_LIST(love_shockers_set_002, 3) = {IMAGE(0x009a80), IMAGE(0x004820),
                                         IMAGE(0x004a40)};
DEFINE_LIST(love_shockers_set_003, 3) = {IMAGE(0x005260), IMAGE(0x004820),
                                         IMAGE(0x004a40)};
DEFINE_LIST(love_shockers_set_004, 2) = {IMAGE(0x005260), IMAGE(0x004a40)};
DEFINE_LIST(love_shockers_set_005, 1) = {IMAGE(0x005260)};

TextureBinding love_shockers_textures[] = {BIND_LIST(love_shockers_set_000),
                                           BIND_LIST(love_shockers_set_001),
                                           BIND_LIST(love_shockers_set_002),
                                           BIND_LIST(love_shockers_set_003),
                                           BIND_LIST(love_shockers_set_004),
                                           BIND_LIST(love_shockers_set_005),
                                           {0, 0}};
