/* DEMO19.AFS's texture lists */
#include "sets.h"

#define REPEAT_SET_08(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x0d004c)}}
#define REPEAT_SET_10(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x184bbc)}}

COMMON_SET_1(set_00);
COMMON_SET_3(set_01);
COMMON_SET_2(set_02);
COMMON_SET_1(set_03);
COMMON_SET_4(set_04);
COMMON_SET_3(set_05);
COMMON_SET_2(set_06);
COMMON_SET_4(set_07);
REPEAT_SET_08(set_08);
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
REPEAT_SET_10(set_10);
TEXTURE_SET(set_11, 4) = {
    INIT_NAMES_AND_LIST(set_11),
    {IMAGE(0x0d659c), IMAGE(0x0d701c), IMAGE(0x0f2d3c), IMAGE(0x13f63c)}};
TEXTURE_SET(set_12, 10) = {INIT_NAMES_AND_LIST(set_12),
                           {IMAGE(0x18a93c), IMAGE(0x1a06bc), IMAGE(0x1a643c),
                            IMAGE(0x1ac1bc), IMAGE(0x1b1f3c), IMAGE(0x1b7cbc),
                            IMAGE(0x1bda3c), IMAGE(0x1c37bc), IMAGE(0x1c953c),
                            IMAGE(0x18483c)}};
REPEAT_SET_08(set_13);
TEXTURE_SET(set_14, 5) = {INIT_NAMES_AND_LIST(set_14),
                          {IMAGE(0x0d659c), IMAGE(0x0f2d3c), IMAGE(0x11c23c),
                           IMAGE(0x11fd3c), IMAGE(0x13f63c)}};
REPEAT_SET_10(set_15);
TEXTURE_SET(set_16, 1) = {INIT_NAMES_AND_LIST(set_16), {IMAGE(0x1cf2bc)}};

TextureBinding demo_19_textures[] = {
    BIND(set_00), BIND(set_01), BIND(set_02), BIND(set_03), BIND(set_04),
    BIND(set_05), BIND(set_06), BIND(set_07), BIND(set_08), BIND(set_09),
    BIND(set_10), BIND(set_11), BIND(set_12), BIND(set_13), BIND(set_14),
    BIND(set_15), BIND(set_16), {0, 0}};
