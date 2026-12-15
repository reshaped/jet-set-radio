/* the lists Kogane's pedestrians draw with */
#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/enemy.h"

#define IMAGE(offset) (demo_buffer + (offset))

DEFINE_LIST(crowd_b_set_000, 1) = {IMAGE(0x000000)};
DEFINE_LIST(crowd_b_set_001, 1) = {IMAGE(0x000d80)};
DEFINE_LIST(crowd_b_set_002, 1) = {IMAGE(0x001b00)};
DEFINE_LIST(crowd_b_set_003, 1) = {IMAGE(0x002880)};
DEFINE_LIST(crowd_b_set_004, 1) = {IMAGE(0x003600)};
DEFINE_LIST(crowd_b_set_005, 1) = {IMAGE(0x004380)};
DEFINE_LIST(crowd_b_set_006, 1) = {IMAGE(0x005100)};
DEFINE_LIST(crowd_b_set_007, 1) = {IMAGE(0x005e80)};
DEFINE_LIST(crowd_b_set_008, 1) = {IMAGE(0x006c00)};
DEFINE_LIST(crowd_b_set_009, 1) = {IMAGE(0x007980)};
DEFINE_LIST(crowd_b_set_010, 1) = {IMAGE(0x008700)};
DEFINE_LIST(crowd_b_set_011, 1) = {IMAGE(0x009480)};
DEFINE_LIST(crowd_b_set_012, 1) = {IMAGE(0x00a200)};
DEFINE_LIST(crowd_b_set_013, 1) = {IMAGE(0x00af80)};
DEFINE_LIST(crowd_b_set_014, 1) = {IMAGE(0x00bd00)};
DEFINE_LIST(crowd_b_set_015, 1) = {IMAGE(0x00ca80)};
DEFINE_LIST(crowd_b_set_016, 1) = {IMAGE(0x00d800)};
DEFINE_LIST(crowd_b_set_017, 1) = {IMAGE(0x00e580)};

TextureBinding crowd_b_textures[] = {BIND_LIST(crowd_b_set_000),
                                     BIND_LIST(crowd_b_set_001),
                                     BIND_LIST(crowd_b_set_002),
                                     BIND_LIST(crowd_b_set_003),
                                     BIND_LIST(crowd_b_set_004),
                                     BIND_LIST(crowd_b_set_005),
                                     BIND_LIST(crowd_b_set_006),
                                     BIND_LIST(crowd_b_set_007),
                                     BIND_LIST(crowd_b_set_008),
                                     BIND_LIST(crowd_b_set_009),
                                     BIND_LIST(crowd_b_set_010),
                                     BIND_LIST(crowd_b_set_011),
                                     BIND_LIST(crowd_b_set_012),
                                     BIND_LIST(crowd_b_set_013),
                                     BIND_LIST(crowd_b_set_014),
                                     BIND_LIST(crowd_b_set_015),
                                     BIND_LIST(crowd_b_set_016),
                                     BIND_LIST(crowd_b_set_017),
                                     {0, 0}};
