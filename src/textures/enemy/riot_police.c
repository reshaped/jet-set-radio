#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/enemy.h"

#define IMAGE(offset) (enemy_buffer + (offset))

DEFINE_LIST(riot_police_set_000, 1) = {IMAGE(0x000000)};
DEFINE_LIST(riot_police_set_001, 1) = {IMAGE(0x000000)};
DEFINE_LIST(riot_police_set_002, 1) = {IMAGE(0x000000)};
DEFINE_LIST(riot_police_set_003, 1) = {IMAGE(0x000000)};

TextureBinding riot_police_textures[] = {BIND_LIST(riot_police_set_000),
                                         BIND_LIST(riot_police_set_001),
                                         BIND_LIST(riot_police_set_002),
                                         BIND_LIST(riot_police_set_003),
                                         {0, 0}};
