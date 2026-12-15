/* DEMO05.AFS's texture lists */
#include "sets.h"

#define REPEAT_SET_11(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x11b6ec)}}
#define REPEAT_SET_13(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x12b70c)}}
#define REPEAT_SET_23(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x218bfc)}}

COMMON_SET_1(set_00);
COMMON_SET_3(set_01);
COMMON_SET_2(set_02);
COMMON_SET_1(set_03);
COMMON_SET_4(set_04);
COMMON_SET_3(set_05);
COMMON_SET_2(set_06);
COMMON_SET_4(set_07);
TEXTURE_SET(set_08, 1) = {INIT_NAMES_AND_LIST(set_08), {IMAGE(0x0d004c)}};
TEXTURE_SET(set_09, 28) = {
    INIT_NAMES_AND_LIST(set_09),
    {IMAGE(0x0d5dcc), IMAGE(0x0dbb4c), IMAGE(0x0e18cc), IMAGE(0x0e264c),
     IMAGE(0x0e83cc), IMAGE(0x0e914c), IMAGE(0x0e9ecc), IMAGE(0x0ebc4c),
     IMAGE(0x0ec9cc), IMAGE(0x0ee74c), IMAGE(0x0f04cc), IMAGE(0x0f124c),
     IMAGE(0x0f2fcc), IMAGE(0x0f4d4c), IMAGE(0x0f6acc), IMAGE(0x0f884c),
     IMAGE(0x0f8bcc), IMAGE(0x0f994c), IMAGE(0x0fb6cc), IMAGE(0x11b6ec),
     IMAGE(0x12b70c), IMAGE(0x13372c), IMAGE(0x1344ac), IMAGE(0x13522c),
     IMAGE(0x14afac), IMAGE(0x160d2c), IMAGE(0x162aac), IMAGE(0x16882c)}};
TEXTURE_SET(set_10, 1) = {INIT_NAMES_AND_LIST(set_10), {IMAGE(0x0fb6cc)}};
REPEAT_SET_11(set_11);
REPEAT_SET_11(set_12);
REPEAT_SET_13(set_13);
REPEAT_SET_13(set_14);
TEXTURE_SET(set_15, 1) = {INIT_NAMES_AND_LIST(set_15), {IMAGE(0x16a5ac)}};
COMMON_SET_1(set_16);
COMMON_SET_4(set_17);
COMMON_SET_3(set_18);
COMMON_SET_2(set_19);
TEXTURE_SET(set_20, 1) = {INIT_NAMES_AND_LIST(set_20), {IMAGE(0x16b32c)}};
TEXTURE_SET(set_21, 1) = {INIT_NAMES_AND_LIST(set_21), {IMAGE(0x1810ac)}};
TEXTURE_SET(set_22, 44) = {
    INIT_NAMES_AND_LIST(set_22),
    {IMAGE(0x182e2c), IMAGE(0x188bac), IMAGE(0x18992c), IMAGE(0x18b6ac),
     IMAGE(0x18d42c), IMAGE(0x18e1ac), IMAGE(0x18ef2c), IMAGE(0x190cac),
     IMAGE(0x1a6a2c), IMAGE(0x1bc7ac), IMAGE(0x1bd52c), IMAGE(0x1be2ac),
     IMAGE(0x1bf02c), IMAGE(0x1bf0fc), IMAGE(0x1c4e7c), IMAGE(0x16882c),
     IMAGE(0x1c6bfc), IMAGE(0x1cc97c), IMAGE(0x1cd6fc), IMAGE(0x1ce47c),
     IMAGE(0x1cf1fc), IMAGE(0x1d4f7c), IMAGE(0x1d6cfc), IMAGE(0x1d8a7c),
     IMAGE(0x1da7fc), IMAGE(0x1db57c), IMAGE(0x1dc2fc), IMAGE(0x1dd07c),
     IMAGE(0x1f2dfc), IMAGE(0x1f3b7c), IMAGE(0x1f58fc), IMAGE(0x1f667c),
     IMAGE(0x1f83fc), IMAGE(0x1fa17c), IMAGE(0x1ffefc), IMAGE(0x205c7c),
     IMAGE(0x2069fc), IMAGE(0x20877c), IMAGE(0x20a4fc), IMAGE(0x20b27c),
     IMAGE(0x20bffc), IMAGE(0x20cd7c), IMAGE(0x20d0fc), IMAGE(0x212e7c)}};
REPEAT_SET_23(set_23);
REPEAT_SET_23(set_24);
REPEAT_SET_23(set_25);

TextureBinding demo_05_textures[] = {
    BIND(set_00), BIND(set_01), BIND(set_02), BIND(set_03), BIND(set_04),
    BIND(set_05), BIND(set_06), BIND(set_07), BIND(set_08), BIND(set_09),
    BIND(set_10), BIND(set_11), BIND(set_12), BIND(set_13), BIND(set_14),
    BIND(set_15), BIND(set_16), BIND(set_17), BIND(set_18), BIND(set_19),
    BIND(set_20), BIND(set_21), BIND(set_22), BIND(set_23), BIND(set_24),
    BIND(set_25), {0, 0}};
