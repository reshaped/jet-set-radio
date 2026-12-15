#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/enemy.h"

#define IMAGE(offset) (enemy_buffer + (offset))

DEFINE_LIST(noise_tanks_set_000, 2) = {IMAGE(0x000000), IMAGE(0x005d80)};
DEFINE_PARTIAL_LIST(noise_tanks_set_001, 2, 1) = {IMAGE(0x000000),
                                                  IMAGE(0x00a5a0)};
DEFINE_LIST(noise_tanks_set_002, 2) = {IMAGE(0x000000), IMAGE(0x00edc0)};
DEFINE_LIST(noise_tanks_set_003, 2) = {IMAGE(0x000000), IMAGE(0x00a5a0)};
DEFINE_LIST(noise_tanks_set_004, 2) = {IMAGE(0x00a5a0), IMAGE(0x0135e0)};
DEFINE_LIST(noise_tanks_set_005, 1) = {IMAGE(0x00a5a0)};

TextureBinding noise_tanks_textures[] = {BIND_LIST(noise_tanks_set_000),
                                         BIND_LIST(noise_tanks_set_001),
                                         BIND_LIST(noise_tanks_set_002),
                                         BIND_LIST(noise_tanks_set_003),
                                         BIND_LIST(noise_tanks_set_004),
                                         BIND_LIST(noise_tanks_set_005),
                                         {0, 0}};
