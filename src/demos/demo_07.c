/* DEMO07.AFS's texture lists */
#include "sets.h"

#define REPEAT_SET_10(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x1411cc)}}

COMMON_SET_1(set_00);
COMMON_SET_3(set_01);
COMMON_SET_2(set_02);
COMMON_SET_1(set_03);
COMMON_SET_4(set_04);
COMMON_SET_3(set_05);
COMMON_SET_2(set_06);
COMMON_SET_4(set_07);
TEXTURE_SET(set_08, 1) = {INIT_NAMES_AND_LIST(set_08), {IMAGE(0x0d004c)}};
TEXTURE_SET(set_09, 24) = {
    INIT_NAMES_AND_LIST(set_09),
    {IMAGE(0x0d0dcc), IMAGE(0x0d6b4c), IMAGE(0x0dc8cc), IMAGE(0x0e264c),
     IMAGE(0x0e83cc), IMAGE(0x0ee14c), IMAGE(0x0f3ecc), IMAGE(0x0f9c4c),
     IMAGE(0x0ff9cc), IMAGE(0x10174c), IMAGE(0x1034cc), IMAGE(0x10524c),
     IMAGE(0x106fcc), IMAGE(0x10cd4c), IMAGE(0x112acc), IMAGE(0x11484c),
     IMAGE(0x11a5cc), IMAGE(0x12034c), IMAGE(0x1260cc), IMAGE(0x12be4c),
     IMAGE(0x131bcc), IMAGE(0x13394c), IMAGE(0x1356cc), IMAGE(0x13b44c)}};
REPEAT_SET_10(set_10);
TEXTURE_SET(set_11, 1) = {INIT_NAMES_AND_LIST(set_11), {IMAGE(0x146f4c)}};
TEXTURE_SET(set_12, 1) = {INIT_NAMES_AND_LIST(set_12), {IMAGE(0x15cccc)}};
TEXTURE_SET(set_13, 44) = {
    INIT_NAMES_AND_LIST(set_13),
    {IMAGE(0x15ea4c), IMAGE(0x1647cc), IMAGE(0x16554c), IMAGE(0x1672cc),
     IMAGE(0x16904c), IMAGE(0x169dcc), IMAGE(0x16ab4c), IMAGE(0x16c8cc),
     IMAGE(0x18264c), IMAGE(0x1983cc), IMAGE(0x19914c), IMAGE(0x199ecc),
     IMAGE(0x19ac4c), IMAGE(0x19ad1c), IMAGE(0x1a0a9c), IMAGE(0x1a281c),
     IMAGE(0x1a459c), IMAGE(0x1aa31c), IMAGE(0x1ab09c), IMAGE(0x1abe1c),
     IMAGE(0x1acb9c), IMAGE(0x1b291c), IMAGE(0x1b469c), IMAGE(0x1b641c),
     IMAGE(0x1b819c), IMAGE(0x1b8f1c), IMAGE(0x1b9c9c), IMAGE(0x1baa1c),
     IMAGE(0x1d079c), IMAGE(0x1d151c), IMAGE(0x1d329c), IMAGE(0x1d401c),
     IMAGE(0x1d5d9c), IMAGE(0x1d7b1c), IMAGE(0x1dd89c), IMAGE(0x1e361c),
     IMAGE(0x1e439c), IMAGE(0x1e611c), IMAGE(0x1e7e9c), IMAGE(0x1e8c1c),
     IMAGE(0x1e999c), IMAGE(0x1ea71c), IMAGE(0x1eaa9c), IMAGE(0x1f081c)}};
REPEAT_SET_10(set_14);
REPEAT_SET_10(set_15);
REPEAT_SET_10(set_16);

TextureBinding demo_07_textures[] = {
    BIND(set_00), BIND(set_01), BIND(set_02), BIND(set_03), BIND(set_04),
    BIND(set_05), BIND(set_06), BIND(set_07), BIND(set_08), BIND(set_09),
    BIND(set_10), BIND(set_11), BIND(set_12), BIND(set_13), BIND(set_14),
    BIND(set_15), BIND(set_16), {0, 0}};
