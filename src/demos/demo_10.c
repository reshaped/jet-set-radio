/* DEMO10.AFS's texture lists */
#include "sets.h"

#define REPEAT_SET_08(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x0d004c)}}
#define REPEAT_SET_09(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x0e5dcc)}}
#define REPEAT_SET_10(id)                                                      \
    TEXTURE_SET(id, 18) = {                                                    \
        INIT_NAMES_AND_LIST(id),                                               \
        {IMAGE(0x0e7b4c), IMAGE(0x0ed8cc), IMAGE(0x0ee64c), IMAGE(0x0f03cc),   \
         IMAGE(0x0f214c), IMAGE(0x0f2ecc), IMAGE(0x0f3c4c), IMAGE(0x0f59cc),   \
         IMAGE(0x10b74c), IMAGE(0x1114cc), IMAGE(0x11724c), IMAGE(0x117fcc),   \
         IMAGE(0x119d4c), IMAGE(0x11bacc), IMAGE(0x11c84c), IMAGE(0x11d5cc),   \
         IMAGE(0x11e34c), IMAGE(0x11e6cc)}}
#define REPEAT_SET_11(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x12444c)}}
#define REPEAT_SET_12(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x12a1cc)}}

COMMON_SET_1(set_00);
COMMON_SET_3(set_01);
COMMON_SET_2(set_02);
COMMON_SET_1(set_03);
COMMON_SET_4(set_04);
COMMON_SET_3(set_05);
COMMON_SET_2(set_06);
COMMON_SET_4(set_07);
REPEAT_SET_08(set_08);
REPEAT_SET_09(set_09);
REPEAT_SET_10(set_10);
REPEAT_SET_11(set_11);
REPEAT_SET_12(set_12);
REPEAT_SET_10(set_13);
REPEAT_SET_11(set_14);
REPEAT_SET_12(set_15);
TEXTURE_SET(set_16, 44) = {
    INIT_NAMES_AND_LIST(set_16),
    {IMAGE(0x0e7b4c), IMAGE(0x0ed8cc), IMAGE(0x0ee64c), IMAGE(0x0f03cc),
     IMAGE(0x0f214c), IMAGE(0x0f2ecc), IMAGE(0x12ff4c), IMAGE(0x131ccc),
     IMAGE(0x147a4c), IMAGE(0x15d7cc), IMAGE(0x15e54c), IMAGE(0x15f2cc),
     IMAGE(0x16004c), IMAGE(0x16011c), IMAGE(0x165e9c), IMAGE(0x167c1c),
     IMAGE(0x16999c), IMAGE(0x16f71c), IMAGE(0x17049c), IMAGE(0x17121c),
     IMAGE(0x171f9c), IMAGE(0x177d1c), IMAGE(0x179a9c), IMAGE(0x0f3c4c),
     IMAGE(0x17b81c), IMAGE(0x17c59c), IMAGE(0x17d31c), IMAGE(0x0f59cc),
     IMAGE(0x17e09c), IMAGE(0x17ee1c), IMAGE(0x180b9c), IMAGE(0x18191c),
     IMAGE(0x18369c), IMAGE(0x10b74c), IMAGE(0x1114cc), IMAGE(0x11724c),
     IMAGE(0x117fcc), IMAGE(0x119d4c), IMAGE(0x11bacc), IMAGE(0x11c84c),
     IMAGE(0x11d5cc), IMAGE(0x11e34c), IMAGE(0x11e6cc), IMAGE(0x18541c)}};
REPEAT_SET_08(set_17);
REPEAT_SET_09(set_18);
REPEAT_SET_12(set_19);
TEXTURE_SET(set_20, 1) = {INIT_NAMES_AND_LIST(set_20), {IMAGE(0x18b19c)}};
TEXTURE_SET(set_21, 1) = {INIT_NAMES_AND_LIST(set_21), {IMAGE(0x19b9bc)}};
TEXTURE_SET(set_22, 1) = {INIT_NAMES_AND_LIST(set_22), {IMAGE(0x1a173c)}};
TEXTURE_SET(set_23, 58) = {
    INIT_NAMES_AND_LIST(set_23),
    {IMAGE(0x1a74bc), IMAGE(0x1a923c), IMAGE(0x1aafbc), IMAGE(0x1b0d3c),
     IMAGE(0x1b6abc), IMAGE(0x1bc83c), IMAGE(0x1c25bc), IMAGE(0x1c833c),
     IMAGE(0x1ce0bc), IMAGE(0x1d3e3c), IMAGE(0x1d9bbc), IMAGE(0x1df93c),
     IMAGE(0x1e06bc), IMAGE(0x1e143c), IMAGE(0x1e71bc), IMAGE(0x1ecf3c),
     IMAGE(0x1f2cbc), IMAGE(0x1f3a3c), IMAGE(0x1f47bc), IMAGE(0x1f553c),
     IMAGE(0x1f62bc), IMAGE(0x1f703c), IMAGE(0x1fcdbc), IMAGE(0x202b3c),
     IMAGE(0x2088bc), IMAGE(0x20a63c), IMAGE(0x20c3bc), IMAGE(0x20e13c),
     IMAGE(0x20eebc), IMAGE(0x214c3c), IMAGE(0x2169bc), IMAGE(0x21873c),
     IMAGE(0x21e4bc), IMAGE(0x22023c), IMAGE(0x225fbc), IMAGE(0x226d3c),
     IMAGE(0x227abc), IMAGE(0x22983c), IMAGE(0x22f5bc), IMAGE(0x23033c),
     IMAGE(0x2310bc), IMAGE(0x231e3c), IMAGE(0x232bbc), IMAGE(0x23893c),
     IMAGE(0x23e6bc), IMAGE(0x24443c), IMAGE(0x24a1bc), IMAGE(0x24bf3c),
     IMAGE(0x24ccbc), IMAGE(0x24ea3c), IMAGE(0x2547bc), IMAGE(0x25a53c),
     IMAGE(0x2602bc), IMAGE(0x26103c), IMAGE(0x261dbc), IMAGE(0x262b3c),
     IMAGE(0x2648bc), IMAGE(0x26663c)}};
TEXTURE_SET(set_24, 1) = {INIT_NAMES_AND_LIST(set_24), {IMAGE(0x2683bc)}};
TEXTURE_SET(set_25, 6) = {INIT_NAMES_AND_LIST(set_25),
                          {IMAGE(0x0ee64c), IMAGE(0x10b74c), IMAGE(0x1114cc),
                           IMAGE(0x11bacc), IMAGE(0x11d5cc), IMAGE(0x18541c)}};

TextureBinding demo_10_textures[] = {
    BIND(set_00), BIND(set_01), BIND(set_02), BIND(set_03), BIND(set_04),
    BIND(set_05), BIND(set_06), BIND(set_07), BIND(set_08), BIND(set_09),
    BIND(set_10), BIND(set_11), BIND(set_12), BIND(set_13), BIND(set_14),
    BIND(set_15), BIND(set_16), BIND(set_17), BIND(set_18), BIND(set_19),
    BIND(set_20), BIND(set_21), BIND(set_22), BIND(set_23), BIND(set_24),
    BIND(set_25), {0, 0}};
