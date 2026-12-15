#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/enemy.h"

#define IMAGE(offset) (enemy_buffer + (offset))

DEFINE_LIST(sniper_set_000, 1) = {IMAGE(0x000000)};
DEFINE_LIST(sniper_set_001, 1) = {IMAGE(0x000000)};

TextureBinding sniper_textures[] = {
    BIND_LIST(sniper_set_000), BIND_LIST(sniper_set_001), {0, 0}};
