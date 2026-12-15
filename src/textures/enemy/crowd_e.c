/* the lists Bantam Street's and Grind Square's pedestrians draw with */
#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/enemy.h"

#define IMAGE(offset) (demo_buffer + (offset))

DEFINE_LIST(crowd_e_set_000, 1) = {IMAGE(0x000000)};
DEFINE_LIST(crowd_e_set_001, 1) = {IMAGE(0x000d80)};
DEFINE_LIST(crowd_e_set_002, 1) = {IMAGE(0x001b00)};
DEFINE_LIST(crowd_e_set_003, 1) = {IMAGE(0x002320)};
DEFINE_LIST(crowd_e_set_004, 1) = {IMAGE(0x002b40)};
DEFINE_LIST(crowd_e_set_005, 1) = {IMAGE(0x003360)};
DEFINE_LIST(crowd_e_set_006, 1) = {IMAGE(0x003b80)};
DEFINE_LIST(crowd_e_set_007, 1) = {IMAGE(0x0043a0)};
DEFINE_LIST(crowd_e_set_008, 1) = {IMAGE(0x004bc0)};
DEFINE_LIST(crowd_e_set_009, 1) = {IMAGE(0x0053e0)};
DEFINE_LIST(crowd_e_set_010, 1) = {IMAGE(0x005c00)};
DEFINE_LIST(crowd_e_set_011, 1) = {IMAGE(0x006420)};
DEFINE_LIST(crowd_e_set_012, 1) = {IMAGE(0x006c40)};
DEFINE_LIST(crowd_e_set_013, 1) = {IMAGE(0x007460)};
DEFINE_LIST(crowd_e_set_014, 1) = {IMAGE(0x007c70)};
DEFINE_LIST(crowd_e_set_015, 1) = {IMAGE(0x008490)};
DEFINE_LIST(crowd_e_set_016, 1) = {IMAGE(0x008cb0)};

TextureBinding crowd_e_textures[] = {
    BIND_LIST(crowd_e_set_000), BIND_LIST(crowd_e_set_001),
    BIND_LIST(crowd_e_set_002), BIND_LIST(crowd_e_set_003),
    BIND_LIST(crowd_e_set_004), BIND_LIST(crowd_e_set_005),
    BIND_LIST(crowd_e_set_006), BIND_LIST(crowd_e_set_007),
    BIND_LIST(crowd_e_set_008), BIND_LIST(crowd_e_set_009),
    BIND_LIST(crowd_e_set_010), BIND_LIST(crowd_e_set_011),
    BIND_LIST(crowd_e_set_012), BIND_LIST(crowd_e_set_013),
    BIND_LIST(crowd_e_set_014), BIND_LIST(crowd_e_set_015),
    BIND_LIST(crowd_e_set_016), {0, 0}};
