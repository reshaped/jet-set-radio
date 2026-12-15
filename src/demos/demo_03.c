/* DEMO03.AFS's texture lists */
#include "sets.h"

#define REPEAT_SET_09(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x110ecc)}}
#define REPEAT_SET_14(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x112c4c)}}

COMMON_SET_1(set_00);
COMMON_SET_3(set_01);
COMMON_SET_2(set_02);
COMMON_SET_1(set_03);
COMMON_SET_3(set_04);
COMMON_SET_2(set_05);
COMMON_SET_4(set_06);
TEXTURE_SET(set_07, 7) = {INIT_NAMES_AND_LIST(set_07),
                          {IMAGE(0x0d004c), IMAGE(0x0d5dcc), IMAGE(0x0da5ec),
                           IMAGE(0x0dee0c), IMAGE(0x0e362c), IMAGE(0x0e53ac),
                           IMAGE(0x0eb12c)}};
TEXTURE_SET(set_08, 1) = {INIT_NAMES_AND_LIST(set_08), {IMAGE(0x0f0eac)}};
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
TEXTURE_SET(set_19, 1) = {INIT_NAMES_AND_LIST(set_19), {IMAGE(0x1139cc)}};
TEXTURE_SET(set_20, 1) = {INIT_NAMES_AND_LIST(set_20), {IMAGE(0x11474c)}};
TEXTURE_SET(set_21, 71) = {
    INIT_NAMES_AND_LIST(set_21),
    {IMAGE(0x118f6c), IMAGE(0x11d78c), IMAGE(0x11e50c), IMAGE(0x11f28c),
     IMAGE(0x12000c), IMAGE(0x120d8c), IMAGE(0x121b0c), IMAGE(0x12288c),
     IMAGE(0x12360c), IMAGE(0x12438c), IMAGE(0x12610c), IMAGE(0x127e8c),
     IMAGE(0x128c0c), IMAGE(0x12e98c), IMAGE(0x1331ac), IMAGE(0x1379cc),
     IMAGE(0x13874c), IMAGE(0x1394cc), IMAGE(0x13a24c), IMAGE(0x13afcc),
     IMAGE(0x13bd4c), IMAGE(0x13cacc), IMAGE(0x14284c), IMAGE(0x1485cc),
     IMAGE(0x14e34c), IMAGE(0x1540cc), IMAGE(0x155e4c), IMAGE(0x15bbcc),
     IMAGE(0x15d94c), IMAGE(0x15f6cc), IMAGE(0x16544c), IMAGE(0x1671cc),
     IMAGE(0x168f4c), IMAGE(0x16eccc), IMAGE(0x174a4c), IMAGE(0x17926c),
     IMAGE(0x17da8c), IMAGE(0x18380c), IMAGE(0x18958c), IMAGE(0x18a30c),
     IMAGE(0x18b08c), IMAGE(0x18ce0c), IMAGE(0x18eb8c), IMAGE(0x19490c),
     IMAGE(0x19568c), IMAGE(0x195a0c), IMAGE(0x19678c), IMAGE(0x19850c),
     IMAGE(0x19e28c), IMAGE(0x1a000c), IMAGE(0x1a1d8c), IMAGE(0x1a3b0c),
     IMAGE(0x1a588c), IMAGE(0x1a660c), IMAGE(0x1ac38c), IMAGE(0x1ae10c),
     IMAGE(0x1b3e8c), IMAGE(0x1b9c0c), IMAGE(0x1bb98c), IMAGE(0x1bba8c),
     IMAGE(0x1bbb8c), IMAGE(0x1bbc8c), IMAGE(0x1bca0c), IMAGE(0x1bcd8c),
     IMAGE(0x1bd10c), IMAGE(0x1bde8c), IMAGE(0x1bec0c), IMAGE(0x19568c),
     IMAGE(0x1b9c0c), IMAGE(0x1bbc8c), IMAGE(0x1bca0c)}};
TEXTURE_SET(set_22, 1) = {INIT_NAMES_AND_LIST(set_22), {IMAGE(0x1bf98c)}};
TEXTURE_SET(set_23, 1) = {INIT_NAMES_AND_LIST(set_23), {IMAGE(0x1c070c)}};
COMMON_SET_1(set_24);
COMMON_SET_4(set_25);
COMMON_SET_3(set_26);
COMMON_SET_2(set_27);
COMMON_SET_4(set_28);

TextureBinding demo_03_textures[] = {
    BIND(set_00), BIND(set_01), BIND(set_02), BIND(set_03), BIND(set_04),
    BIND(set_05), BIND(set_06), BIND(set_07), BIND(set_08), BIND(set_09),
    BIND(set_10), BIND(set_11), BIND(set_12), BIND(set_13), BIND(set_14),
    BIND(set_15), BIND(set_16), BIND(set_17), BIND(set_18), BIND(set_19),
    BIND(set_20), BIND(set_21), BIND(set_22), BIND(set_23), BIND(set_24),
    BIND(set_25), BIND(set_26), BIND(set_27), BIND(set_28), {0, 0}};
