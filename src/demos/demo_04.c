/* DEMO04.AFS's texture lists */
#include "sets.h"

#define REPEAT_SET_09(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x11242c)}}
#define REPEAT_SET_14(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x1141ac)}}

COMMON_SET_1(set_00);
COMMON_SET_3(set_01);
COMMON_SET_2(set_02);
COMMON_SET_1(set_03);
COMMON_SET_3(set_04);
COMMON_SET_2(set_05);
COMMON_SET_4(set_06);
TEXTURE_SET(set_07, 7) = {INIT_NAMES_AND_LIST(set_07),
                          {IMAGE(0x0d004c), IMAGE(0x0d5dcc), IMAGE(0x0dbb4c),
                           IMAGE(0x0e036c), IMAGE(0x0e4b8c), IMAGE(0x0e690c),
                           IMAGE(0x0ec68c)}};
TEXTURE_SET(set_08, 1) = {INIT_NAMES_AND_LIST(set_08), {IMAGE(0x0f240c)}};
REPEAT_SET_09(set_09);
REPEAT_SET_09(set_10);
REPEAT_SET_09(set_11);
REPEAT_SET_09(set_12);
REPEAT_SET_09(set_13);
REPEAT_SET_14(set_14);
REPEAT_SET_14(set_15);
REPEAT_SET_14(set_16);
REPEAT_SET_14(set_17);
REPEAT_SET_14(set_18);
TEXTURE_SET(set_19, 1) = {INIT_NAMES_AND_LIST(set_19), {IMAGE(0x114f2c)}};
TEXTURE_SET(set_20, 1) = {INIT_NAMES_AND_LIST(set_20), {IMAGE(0x115cac)}};
TEXTURE_SET(set_21, 71) = {
    INIT_NAMES_AND_LIST(set_21),
    {IMAGE(0x11a4cc), IMAGE(0x11ecec), IMAGE(0x11fa6c), IMAGE(0x1207ec),
     IMAGE(0x12156c), IMAGE(0x1222ec), IMAGE(0x12306c), IMAGE(0x123dec),
     IMAGE(0x124b6c), IMAGE(0x1258ec), IMAGE(0x12766c), IMAGE(0x1293ec),
     IMAGE(0x12a16c), IMAGE(0x12feec), IMAGE(0x13470c), IMAGE(0x138f2c),
     IMAGE(0x139cac), IMAGE(0x13aa2c), IMAGE(0x13b7ac), IMAGE(0x13c52c),
     IMAGE(0x13d2ac), IMAGE(0x13e02c), IMAGE(0x143dac), IMAGE(0x149b2c),
     IMAGE(0x14f8ac), IMAGE(0x15562c), IMAGE(0x1573ac), IMAGE(0x15d12c),
     IMAGE(0x15eeac), IMAGE(0x160c2c), IMAGE(0x1669ac), IMAGE(0x16872c),
     IMAGE(0x16a4ac), IMAGE(0x17022c), IMAGE(0x175fac), IMAGE(0x17a7cc),
     IMAGE(0x17efec), IMAGE(0x184d6c), IMAGE(0x18aaec), IMAGE(0x18b86c),
     IMAGE(0x18c5ec), IMAGE(0x18e36c), IMAGE(0x1900ec), IMAGE(0x195e6c),
     IMAGE(0x196bec), IMAGE(0x196f6c), IMAGE(0x197cec), IMAGE(0x199a6c),
     IMAGE(0x19f7ec), IMAGE(0x1a156c), IMAGE(0x1a32ec), IMAGE(0x1a506c),
     IMAGE(0x1a6dec), IMAGE(0x1a7b6c), IMAGE(0x1ad8ec), IMAGE(0x1af66c),
     IMAGE(0x1b53ec), IMAGE(0x1bb16c), IMAGE(0x1bceec), IMAGE(0x1bcfec),
     IMAGE(0x1bd0ec), IMAGE(0x1bd1ec), IMAGE(0x1bdf6c), IMAGE(0x1be2ec),
     IMAGE(0x1be66c), IMAGE(0x1bf3ec), IMAGE(0x1c016c), IMAGE(0x196bec),
     IMAGE(0x1bb16c), IMAGE(0x1bd1ec), IMAGE(0x1bdf6c)}};
TEXTURE_SET(set_22, 1) = {INIT_NAMES_AND_LIST(set_22), {IMAGE(0x1c0eec)}};
TEXTURE_SET(set_23, 1) = {INIT_NAMES_AND_LIST(set_23), {IMAGE(0x1c1c6c)}};
COMMON_SET_1(set_24);
COMMON_SET_3(set_25);
COMMON_SET_2(set_26);
COMMON_SET_4(set_27);

TextureBinding demo_04_textures[] = {
    BIND(set_00), BIND(set_01), BIND(set_02), BIND(set_03), BIND(set_04),
    BIND(set_05), BIND(set_06), BIND(set_07), BIND(set_08), BIND(set_09),
    BIND(set_10), BIND(set_11), BIND(set_12), BIND(set_13), BIND(set_14),
    BIND(set_15), BIND(set_16), BIND(set_17), BIND(set_18), BIND(set_19),
    BIND(set_20), BIND(set_21), BIND(set_22), BIND(set_23), BIND(set_24),
    BIND(set_25), BIND(set_26), BIND(set_27), {0, 0}};
