#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/enemy.h"

#define IMAGE(offset) (enemy_buffer + (offset))

DEFINE_LIST(turban_set_000, 2) = {IMAGE(0x000000), IMAGE(0x005d80)};
DEFINE_LIST(turban_set_001, 1) = {IMAGE(0x000000)};
DEFINE_LIST(turban_set_002, 1) = {IMAGE(0x000000)};

TextureBinding turban_textures[] = {BIND_LIST(turban_set_000),
                                    BIND_LIST(turban_set_001),
                                    BIND_LIST(turban_set_002),
                                    {0, 0}};
