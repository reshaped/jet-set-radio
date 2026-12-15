#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/enemy.h"

#define IMAGE(offset) (enemy_buffer + (offset))

DEFINE_LIST(dog_set_000, 1) = {IMAGE(0x000000)};
DEFINE_LIST(dog_set_001, 1) = {IMAGE(0x000000)};

TextureBinding dog_textures[] = {
    BIND_LIST(dog_set_000), BIND_LIST(dog_set_001), {0, 0}};
