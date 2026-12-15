#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/enemy.h"

#define IMAGE(offset) (enemy_buffer + (offset))

DEFINE_LIST(poison_jam_set_000, 2) = {IMAGE(0x000000), IMAGE(0x004820)};
DEFINE_LIST(poison_jam_set_001, 1) = {IMAGE(0x005040)};
DEFINE_LIST(poison_jam_set_002, 2) = {IMAGE(0x009860), IMAGE(0x004820)};
DEFINE_LIST(poison_jam_set_003, 2) = {IMAGE(0x005040), IMAGE(0x004820)};
DEFINE_LIST(poison_jam_set_004, 2) = {IMAGE(0x005040), IMAGE(0x004820)};
DEFINE_LIST(poison_jam_set_005, 1) = {IMAGE(0x005040)};

TextureBinding poison_jam_textures[] = {BIND_LIST(poison_jam_set_000),
                                        BIND_LIST(poison_jam_set_001),
                                        BIND_LIST(poison_jam_set_002),
                                        BIND_LIST(poison_jam_set_003),
                                        BIND_LIST(poison_jam_set_004),
                                        BIND_LIST(poison_jam_set_005),
                                        {0, 0}};
