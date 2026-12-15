/* DEMO20.AFS's texture lists */
#include "sets.h"

COMMON_SET_1(set_00);
COMMON_SET_3(set_01);
COMMON_SET_2(set_02);
COMMON_SET_1(set_03);
COMMON_SET_4(set_04);
COMMON_SET_3(set_05);
COMMON_SET_2(set_06);
COMMON_SET_4(set_07);
TEXTURE_SET(set_08, 1) = {INIT_NAMES_AND_LIST(set_08), {IMAGE(0x0d004c)}};
TEXTURE_SET(set_09, 63) = {
    INIT_NAMES_AND_LIST(set_09),
    {IMAGE(0x0d011c), IMAGE(0x0d049c), IMAGE(0x0d621c), IMAGE(0x0d659c),
     IMAGE(0x0d691c), IMAGE(0x0d6c9c), IMAGE(0x0d701c), IMAGE(0x0d70ec),
     IMAGE(0x0d8e6c), IMAGE(0x0d8f3c), IMAGE(0x0d92bc), IMAGE(0x0d963c),
     IMAGE(0x0df3bc), IMAGE(0x0e113c), IMAGE(0x0e2ebc), IMAGE(0x0e4c3c),
     IMAGE(0x0e59bc), IMAGE(0x0e773c), IMAGE(0x0e94bc), IMAGE(0x0eb23c),
     IMAGE(0x0ecfbc), IMAGE(0x0f2d3c), IMAGE(0x0f8abc), IMAGE(0x0fe83c),
     IMAGE(0x1005bc), IMAGE(0x10233c), IMAGE(0x1040bc), IMAGE(0x105e3c),
     IMAGE(0x107bbc), IMAGE(0x10993c), IMAGE(0x10b6bc), IMAGE(0x10c43c),
     IMAGE(0x10e1bc), IMAGE(0x10ef3c), IMAGE(0x110cbc), IMAGE(0x11103c),
     IMAGE(0x11113c), IMAGE(0x112ebc), IMAGE(0x114c3c), IMAGE(0x1169bc),
     IMAGE(0x11873c), IMAGE(0x11a4bc), IMAGE(0x11c23c), IMAGE(0x11dfbc),
     IMAGE(0x11fd3c), IMAGE(0x121abc), IMAGE(0x121e3c), IMAGE(0x122bbc),
     IMAGE(0x122f3c), IMAGE(0x1232bc), IMAGE(0x12503c), IMAGE(0x126dbc),
     IMAGE(0x128b3c), IMAGE(0x1298bc), IMAGE(0x13f63c), IMAGE(0x1553bc),
     IMAGE(0x16b13c), IMAGE(0x180ebc), IMAGE(0x18123c), IMAGE(0x181fbc),
     IMAGE(0x182d3c), IMAGE(0x183abc), IMAGE(0x18483c)}};
TEXTURE_SET(set_10, 1) = {INIT_NAMES_AND_LIST(set_10), {IMAGE(0x184bbc)}};
TEXTURE_SET(set_11, 4) = {
    INIT_NAMES_AND_LIST(set_11),
    {IMAGE(0x0d659c), IMAGE(0x0d701c), IMAGE(0x0f2d3c), IMAGE(0x13f63c)}};
TEXTURE_SET(set_12, 10) = {INIT_NAMES_AND_LIST(set_12),
                           {IMAGE(0x18a93c), IMAGE(0x1a06bc), IMAGE(0x1a643c),
                            IMAGE(0x1ac1bc), IMAGE(0x1b1f3c), IMAGE(0x1b7cbc),
                            IMAGE(0x1bda3c), IMAGE(0x1c37bc), IMAGE(0x1c953c),
                            IMAGE(0x18483c)}};
TEXTURE_SET(set_13, 1) = {INIT_NAMES_AND_LIST(set_13), {IMAGE(0x1cf2bc)}};
TEXTURE_SET(set_14, 1) = {INIT_NAMES_AND_LIST(set_14), {IMAGE(0x1dfadc)}};
TEXTURE_SET(set_15, 58) = {
    INIT_NAMES_AND_LIST(set_15),
    {IMAGE(0x1e585c), IMAGE(0x1e75dc), IMAGE(0x1e935c), IMAGE(0x1ef0dc),
     IMAGE(0x1f4e5c), IMAGE(0x1fabdc), IMAGE(0x20095c), IMAGE(0x2066dc),
     IMAGE(0x20c45c), IMAGE(0x2121dc), IMAGE(0x217f5c), IMAGE(0x21dcdc),
     IMAGE(0x21ea5c), IMAGE(0x21f7dc), IMAGE(0x22555c), IMAGE(0x22b2dc),
     IMAGE(0x23105c), IMAGE(0x231ddc), IMAGE(0x232b5c), IMAGE(0x2338dc),
     IMAGE(0x23465c), IMAGE(0x2353dc), IMAGE(0x23b15c), IMAGE(0x240edc),
     IMAGE(0x246c5c), IMAGE(0x2489dc), IMAGE(0x24a75c), IMAGE(0x24c4dc),
     IMAGE(0x24d25c), IMAGE(0x252fdc), IMAGE(0x254d5c), IMAGE(0x256adc),
     IMAGE(0x25c85c), IMAGE(0x25e5dc), IMAGE(0x26435c), IMAGE(0x2650dc),
     IMAGE(0x265e5c), IMAGE(0x267bdc), IMAGE(0x26d95c), IMAGE(0x26e6dc),
     IMAGE(0x26f45c), IMAGE(0x2701dc), IMAGE(0x270f5c), IMAGE(0x276cdc),
     IMAGE(0x27ca5c), IMAGE(0x2827dc), IMAGE(0x28855c), IMAGE(0x28a2dc),
     IMAGE(0x28b05c), IMAGE(0x28cddc), IMAGE(0x292b5c), IMAGE(0x2988dc),
     IMAGE(0x29e65c), IMAGE(0x29f3dc), IMAGE(0x2a015c), IMAGE(0x2a0edc),
     IMAGE(0x2a2c5c), IMAGE(0x2a49dc)}};
TEXTURE_SET(set_16, 1) = {INIT_NAMES_AND_LIST(set_16), {IMAGE(0x2a675c)}};

TextureBinding demo_20_textures[] = {
    BIND(set_00), BIND(set_01), BIND(set_02), BIND(set_03), BIND(set_04),
    BIND(set_05), BIND(set_06), BIND(set_07), BIND(set_08), BIND(set_09),
    BIND(set_10), BIND(set_11), BIND(set_12), BIND(set_13), BIND(set_14),
    BIND(set_15), BIND(set_16), {0, 0}};
