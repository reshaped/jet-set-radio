/* each set holds as many images as helicopter.c's set of the same number.
 * two sets share an image here where the same two share one there.
 * enemy/enemy_resources.c names the same set numbers in both tables */
#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/enemy.h"

#define IMAGE(offset) (enemy_buffer + (offset))

DEFINE_LIST(alternate_helicopter_set_000, 1) = {IMAGE(0x000000)};
DEFINE_LIST(alternate_helicopter_set_001, 1) = {IMAGE(0x000000)};
DEFINE_LIST(alternate_helicopter_set_002, 1) = {IMAGE(0x000000)};
DEFINE_LIST(alternate_helicopter_set_003, 2) = {IMAGE(0x001820),
                                                IMAGE(0x0075a0)};
DEFINE_LIST(alternate_helicopter_set_004, 1) = {IMAGE(0x0075a0)};
DEFINE_LIST(alternate_helicopter_set_005, 1) = {IMAGE(0x008320)};
DEFINE_LIST(alternate_helicopter_set_006, 1) = {IMAGE(0x001820)};
DEFINE_LIST(alternate_helicopter_set_007, 1) = {IMAGE(0x008b40)};
DEFINE_LIST(alternate_helicopter_set_008, 1) = {IMAGE(0x008b40)};
DEFINE_LIST(alternate_helicopter_set_009, 1) = {IMAGE(0x001820)};

TextureBinding alternate_helicopter_textures[] = {
    BIND_LIST(alternate_helicopter_set_000),
    BIND_LIST(alternate_helicopter_set_001),
    BIND_LIST(alternate_helicopter_set_002),
    BIND_LIST(alternate_helicopter_set_003),
    BIND_LIST(alternate_helicopter_set_004),
    BIND_LIST(alternate_helicopter_set_005),
    BIND_LIST(alternate_helicopter_set_006),
    BIND_LIST(alternate_helicopter_set_007),
    BIND_LIST(alternate_helicopter_set_008),
    BIND_LIST(alternate_helicopter_set_009),
    {0, 0}};
