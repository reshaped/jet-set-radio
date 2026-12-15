#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/enemy.h"

#define IMAGE(offset) (enemy_buffer + (offset))

DEFINE_LIST(parachutist_set_000, 1) = {IMAGE(0x000000)};
DEFINE_LIST(parachutist_set_001, 1) = {IMAGE(0x000000)};
DEFINE_LIST(parachutist_set_002, 1) = {IMAGE(0x000000)};
DEFINE_LIST(parachutist_set_003, 1) = {IMAGE(0x000000)};
DEFINE_LIST(parachutist_set_004, 1) = {IMAGE(0x000000)};
DEFINE_LIST(parachutist_set_005, 1) = {IMAGE(0x000000)};
DEFINE_LIST(parachutist_set_006, 1) = {IMAGE(0x000000)};
DEFINE_LIST(parachutist_set_007, 1) = {IMAGE(0x000000)};

TextureBinding parachutist_textures[] = {BIND_LIST(parachutist_set_000),
                                         BIND_LIST(parachutist_set_001),
                                         BIND_LIST(parachutist_set_002),
                                         BIND_LIST(parachutist_set_003),
                                         BIND_LIST(parachutist_set_004),
                                         BIND_LIST(parachutist_set_005),
                                         BIND_LIST(parachutist_set_006),
                                         BIND_LIST(parachutist_set_007),
                                         {0, 0}};
