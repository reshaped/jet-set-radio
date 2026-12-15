/* DEMO08.AFS's texture lists */
#include "sets.h"

#define REPEAT_SET_05(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x0d632c)}}
#define REPEAT_SET_10(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x0f70cc)}}
#define REPEAT_SET_12(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x0f8e4c)}}
#define REPEAT_SET_20(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x2065cc)}}
#define REPEAT_SET_28(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x2993ec)}}

COMMON_SET_1(set_00);
COMMON_SET_3(set_01);
COMMON_SET_2(set_02);
COMMON_SET_1(set_03);
TEXTURE_SET(set_04, 2) = {INIT_NAMES_AND_LIST(set_04),
                          {IMAGE(0x0cf82c), IMAGE(0x0d55ac)}};
REPEAT_SET_05(set_05);
COMMON_SET_3(set_06);
COMMON_SET_2(set_07);
REPEAT_SET_05(set_08);
TEXTURE_SET(set_09, 1) = {INIT_NAMES_AND_LIST(set_09), {IMAGE(0x0d70ac)}};
REPEAT_SET_10(set_10);
REPEAT_SET_10(set_11);
REPEAT_SET_12(set_12);
REPEAT_SET_12(set_13);
REPEAT_SET_12(set_14);
REPEAT_SET_12(set_15);
TEXTURE_SET(set_16, 1) = {INIT_NAMES_AND_LIST(set_16), {IMAGE(0x0f9bcc)}};
TEXTURE_SET(set_17, 1) = {INIT_NAMES_AND_LIST(set_17), {IMAGE(0x10f94c)}};
TEXTURE_SET(set_18, 53) = {
    INIT_NAMES_AND_LIST(set_18),
    {IMAGE(0x1116cc), IMAGE(0x11244c), IMAGE(0x1181cc), IMAGE(0x11df4c),
     IMAGE(0x123ccc), IMAGE(0x129a4c), IMAGE(0x12f7cc), IMAGE(0x13554c),
     IMAGE(0x13b2cc), IMAGE(0x14104c), IMAGE(0x146dcc), IMAGE(0x147b4c),
     IMAGE(0x1488cc), IMAGE(0x14964c), IMAGE(0x14a3cc), IMAGE(0x15014c),
     IMAGE(0x155ecc), IMAGE(0x15bc4c), IMAGE(0x15d9cc), IMAGE(0x15f74c),
     IMAGE(0x1614cc), IMAGE(0x16724c), IMAGE(0x16cfcc), IMAGE(0x172d4c),
     IMAGE(0x174acc), IMAGE(0x17a84c), IMAGE(0x17b5cc), IMAGE(0x18134c),
     IMAGE(0x1870cc), IMAGE(0x18ce4c), IMAGE(0x192bcc), IMAGE(0x19894c),
     IMAGE(0x19e6cc), IMAGE(0x1a444c), IMAGE(0x1aa1cc), IMAGE(0x1abf4c),
     IMAGE(0x1adccc), IMAGE(0x1aea4c), IMAGE(0x1aedcc), IMAGE(0x1b4b4c),
     IMAGE(0x1b68cc), IMAGE(0x1bc64c), IMAGE(0x1c23cc), IMAGE(0x1c814c),
     IMAGE(0x1c9ecc), IMAGE(0x1cfc4c), IMAGE(0x1d59cc), IMAGE(0x1db74c),
     IMAGE(0x1e14cc), IMAGE(0x1e724c), IMAGE(0x1ecfcc), IMAGE(0x202d4c),
     IMAGE(0x204acc)}};
TEXTURE_SET(set_19, 1) = {INIT_NAMES_AND_LIST(set_19), {IMAGE(0x20584c)}};
REPEAT_SET_20(set_20);
REPEAT_SET_20(set_21);
TEXTURE_SET(set_22, 1) = {INIT_NAMES_AND_LIST(set_22), {IMAGE(0x20734c)}};
TEXTURE_SET(set_23, 1) = {INIT_NAMES_AND_LIST(set_23), {IMAGE(0x2080cc)}};
TEXTURE_SET(set_24, 1) = {INIT_NAMES_AND_LIST(set_24), {IMAGE(0x208e4c)}};
TEXTURE_SET(set_25, 1) = {INIT_NAMES_AND_LIST(set_25), {IMAGE(0x209bcc)}};
TEXTURE_SET(set_26, 24) = {
    INIT_NAMES_AND_LIST(set_26),
    {IMAGE(0x21a3ec), IMAGE(0x21c16c), IMAGE(0x221eec), IMAGE(0x227c6c),
     IMAGE(0x2289ec), IMAGE(0x22e76c), IMAGE(0x2344ec), IMAGE(0x23a26c),
     IMAGE(0x23ffec), IMAGE(0x240d6c), IMAGE(0x246aec), IMAGE(0x24c86c),
     IMAGE(0x2525ec), IMAGE(0x25436c), IMAGE(0x25a0ec), IMAGE(0x25fe6c),
     IMAGE(0x261bec), IMAGE(0x26396c), IMAGE(0x2656ec), IMAGE(0x26b46c),
     IMAGE(0x2711ec), IMAGE(0x271f6c), IMAGE(0x273cec), IMAGE(0x279a6c)}};
TEXTURE_SET(set_27, 9) = {INIT_NAMES_AND_LIST(set_27),
                          {IMAGE(0x27f7ec), IMAGE(0x28156c), IMAGE(0x2872ec),
                           IMAGE(0x174acc), IMAGE(0x28d06c), IMAGE(0x292dec),
                           IMAGE(0x294b6c), IMAGE(0x2958ec), IMAGE(0x29766c)}};
REPEAT_SET_28(set_28);
REPEAT_SET_28(set_29);
REPEAT_SET_28(set_30);

TextureBinding demo_08_textures[] = {
    BIND(set_00), BIND(set_01), BIND(set_02), BIND(set_03), BIND(set_04),
    BIND(set_05), BIND(set_06), BIND(set_07), BIND(set_08), BIND(set_09),
    BIND(set_10), BIND(set_11), BIND(set_12), BIND(set_13), BIND(set_14),
    BIND(set_15), BIND(set_16), BIND(set_17), BIND(set_18), BIND(set_19),
    BIND(set_20), BIND(set_21), BIND(set_22), BIND(set_23), BIND(set_24),
    BIND(set_25), BIND(set_26), BIND(set_27), BIND(set_28), BIND(set_29),
    BIND(set_30), {0, 0}};
