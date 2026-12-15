#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/enemy.h"

#define IMAGE(offset) (enemy_buffer + (offset))

#define PART_IMAGES                                                            \
    {                                                                          \
        IMAGE(0x000000), IMAGE(0x000c20), IMAGE(0x001840), IMAGE(0x002460),    \
        IMAGE(0x003080), IMAGE(0x003ca0), IMAGE(0x0048c0), IMAGE(0x0054e0),    \
        IMAGE(0x006100), IMAGE(0x006d20),                                      \
    }

DEFINE_LIST(denki_set_000, 10) = PART_IMAGES;
DEFINE_LIST(denki_set_001, 10) = PART_IMAGES;
DEFINE_LIST(denki_set_002, 10) = PART_IMAGES;
DEFINE_LIST(denki_set_003, 10) = PART_IMAGES;
DEFINE_LIST(denki_set_004, 1) = {IMAGE(0x006d20)};
DEFINE_LIST(denki_set_005, 1) = {IMAGE(0x008540)};
DEFINE_LIST(denki_set_006, 1) = {IMAGE(0x008540)};

TextureBinding denki_textures[] = {
    BIND_LIST(denki_set_000), BIND_LIST(denki_set_001),
    BIND_LIST(denki_set_002), BIND_LIST(denki_set_003),
    BIND_LIST(denki_set_004), BIND_LIST(denki_set_005),
    BIND_LIST(denki_set_006), {0, 0}};
