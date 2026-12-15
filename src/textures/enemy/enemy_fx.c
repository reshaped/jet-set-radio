/* effect/pulse.c draws its pulses with set 002. a pulse's timer, which wraps
 * at 8, selects its image */
#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/enemy.h"

#define IMAGE(offset) (demo_buffer + (offset))

DEFINE_LIST(enemy_fx_set_000, 1) = {IMAGE(0x000000)};
DEFINE_LIST(enemy_fx_set_001, 1) = {IMAGE(0x000000)};
DEFINE_LIST(enemy_fx_set_002, 8) = {
    IMAGE(0x0000a0), IMAGE(0x0008c0), IMAGE(0x0010e0), IMAGE(0x001900),
    IMAGE(0x002120), IMAGE(0x002940), IMAGE(0x003160), IMAGE(0x003980),
};
DEFINE_LIST(enemy_fx_set_003, 1) = {IMAGE(0x0000a0)};
DEFINE_LIST(enemy_fx_set_004, 1) = {IMAGE(0x0041a0)};
DEFINE_LIST(enemy_fx_set_005, 1) = {IMAGE(0x0041a0)};
DEFINE_LIST(enemy_fx_set_006, 1) = {IMAGE(0x0049c0)};
DEFINE_LIST(enemy_fx_set_007, 1) = {IMAGE(0x0049c0)};
DEFINE_LIST(enemy_fx_set_008, 1) = {IMAGE(0x0041a0)};
DEFINE_LIST(enemy_fx_set_009, 1) = {IMAGE(0x0051e0)};
DEFINE_LIST(enemy_fx_set_010, 1) = {IMAGE(0x0041a0)};

TextureBinding enemy_fx_textures[] = {
    BIND_LIST(enemy_fx_set_000), BIND_LIST(enemy_fx_set_001),
    BIND_LIST(enemy_fx_set_002), BIND_LIST(enemy_fx_set_003),
    BIND_LIST(enemy_fx_set_004), BIND_LIST(enemy_fx_set_005),
    BIND_LIST(enemy_fx_set_006), BIND_LIST(enemy_fx_set_007),
    BIND_LIST(enemy_fx_set_008), BIND_LIST(enemy_fx_set_009),
    BIND_LIST(enemy_fx_set_010), {0, 0}};
