/* DEMO27.AFS's texture lists */
#include "sets.h"

#define REPEAT_SET_00(id)                                                      \
    TEXTURE_SET(id, 5) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x000000), IMAGE(0x004820), IMAGE(0x00a5a0),  \
                           IMAGE(0x00edc0), IMAGE(0x014b40)}}
#define REPEAT_SET_01(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x019360)}}
#define REPEAT_SET_02(id)                                                      \
    TEXTURE_SET(id, 8) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x000000), IMAGE(0x004820), IMAGE(0x019b80),  \
                           IMAGE(0x01f900), IMAGE(0x025680), IMAGE(0x0296a0),  \
                           IMAGE(0x02a420), IMAGE(0x02b1a0)}}
#define REPEAT_SET_03(id)                                                      \
    TEXTURE_SET(id, 4) = {                                                     \
        INIT_NAMES_AND_LIST(id),                                               \
        {IMAGE(0x01f900), IMAGE(0x030f20), IMAGE(0x031ca0), IMAGE(0x032a20)}}

REPEAT_SET_00(set_00);
REPEAT_SET_01(set_01);
REPEAT_SET_02(set_02);
REPEAT_SET_03(set_03);
REPEAT_SET_01(set_04);
REPEAT_SET_00(set_05);
REPEAT_SET_00(set_06);
REPEAT_SET_01(set_07);
REPEAT_SET_02(set_08);
REPEAT_SET_03(set_09);
REPEAT_SET_01(set_10);
REPEAT_SET_00(set_11);
REPEAT_SET_01(set_12);
REPEAT_SET_02(set_13);
REPEAT_SET_03(set_14);
REPEAT_SET_01(set_15);

TextureBinding demo_27_textures[] = {
    BIND(set_00), BIND(set_01), BIND(set_02), BIND(set_03), BIND(set_04),
    BIND(set_05), BIND(set_06), BIND(set_07), BIND(set_08), BIND(set_09),
    BIND(set_10), BIND(set_11), BIND(set_12), BIND(set_13), BIND(set_14),
    BIND(set_15), {0, 0}};
