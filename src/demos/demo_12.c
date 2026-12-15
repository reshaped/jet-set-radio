/* DEMO12.AFS's texture lists */
#include "sets.h"

#define REPEAT_SET_08(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x0d05ac)}}
#define REPEAT_SET_09(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x0e632c)}}
#define REPEAT_SET_10(id)                                                      \
    TEXTURE_SET(id, 18) = {                                                    \
        INIT_NAMES_AND_LIST(id),                                               \
        {IMAGE(0x0e80ac), IMAGE(0x0ede2c), IMAGE(0x0eebac), IMAGE(0x0f092c),   \
         IMAGE(0x0f26ac), IMAGE(0x0f342c), IMAGE(0x0f41ac), IMAGE(0x0f5f2c),   \
         IMAGE(0x10bcac), IMAGE(0x111a2c), IMAGE(0x1177ac), IMAGE(0x11852c),   \
         IMAGE(0x11a2ac), IMAGE(0x11c02c), IMAGE(0x11cdac), IMAGE(0x11db2c),   \
         IMAGE(0x11e8ac), IMAGE(0x11ec2c)}}
#define REPEAT_SET_11(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x1249ac)}}
#define REPEAT_SET_12(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x12a72c)}}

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
    {IMAGE(0x0e80ac), IMAGE(0x0ede2c), IMAGE(0x0eebac), IMAGE(0x0f092c),
     IMAGE(0x0f26ac), IMAGE(0x0f342c), IMAGE(0x1304ac), IMAGE(0x13222c),
     IMAGE(0x147fac), IMAGE(0x15dd2c), IMAGE(0x15eaac), IMAGE(0x15f82c),
     IMAGE(0x1605ac), IMAGE(0x16067c), IMAGE(0x1663fc), IMAGE(0x16817c),
     IMAGE(0x169efc), IMAGE(0x16fc7c), IMAGE(0x1709fc), IMAGE(0x17177c),
     IMAGE(0x1724fc), IMAGE(0x17827c), IMAGE(0x179ffc), IMAGE(0x0f41ac),
     IMAGE(0x17bd7c), IMAGE(0x17cafc), IMAGE(0x17d87c), IMAGE(0x0f5f2c),
     IMAGE(0x17e5fc), IMAGE(0x17f37c), IMAGE(0x1810fc), IMAGE(0x181e7c),
     IMAGE(0x183bfc), IMAGE(0x10bcac), IMAGE(0x111a2c), IMAGE(0x1177ac),
     IMAGE(0x11852c), IMAGE(0x11a2ac), IMAGE(0x11c02c), IMAGE(0x11cdac),
     IMAGE(0x11db2c), IMAGE(0x11e8ac), IMAGE(0x11ec2c), IMAGE(0x18597c)}};
REPEAT_SET_08(set_17);
REPEAT_SET_09(set_18);
REPEAT_SET_12(set_19);
TEXTURE_SET(set_20, 1) = {INIT_NAMES_AND_LIST(set_20), {IMAGE(0x18b6fc)}};
TEXTURE_SET(set_21, 1) = {INIT_NAMES_AND_LIST(set_21), {IMAGE(0x19bf1c)}};
TEXTURE_SET(set_22, 1) = {INIT_NAMES_AND_LIST(set_22), {IMAGE(0x1a1c9c)}};
TEXTURE_SET(set_23, 58) = {
    INIT_NAMES_AND_LIST(set_23),
    {IMAGE(0x1a7a1c), IMAGE(0x1a979c), IMAGE(0x1ab51c), IMAGE(0x1b129c),
     IMAGE(0x1b701c), IMAGE(0x1bcd9c), IMAGE(0x1c2b1c), IMAGE(0x1c889c),
     IMAGE(0x1ce61c), IMAGE(0x1d439c), IMAGE(0x1da11c), IMAGE(0x1dfe9c),
     IMAGE(0x1e0c1c), IMAGE(0x1e199c), IMAGE(0x1e771c), IMAGE(0x1ed49c),
     IMAGE(0x1f321c), IMAGE(0x1f3f9c), IMAGE(0x1f4d1c), IMAGE(0x1f5a9c),
     IMAGE(0x1f681c), IMAGE(0x1f759c), IMAGE(0x1fd31c), IMAGE(0x20309c),
     IMAGE(0x208e1c), IMAGE(0x20ab9c), IMAGE(0x20c91c), IMAGE(0x20e69c),
     IMAGE(0x20f41c), IMAGE(0x21519c), IMAGE(0x216f1c), IMAGE(0x218c9c),
     IMAGE(0x21ea1c), IMAGE(0x22079c), IMAGE(0x22651c), IMAGE(0x22729c),
     IMAGE(0x22801c), IMAGE(0x229d9c), IMAGE(0x22fb1c), IMAGE(0x23089c),
     IMAGE(0x23161c), IMAGE(0x23239c), IMAGE(0x23311c), IMAGE(0x238e9c),
     IMAGE(0x23ec1c), IMAGE(0x24499c), IMAGE(0x24a71c), IMAGE(0x24c49c),
     IMAGE(0x24d21c), IMAGE(0x24ef9c), IMAGE(0x254d1c), IMAGE(0x25aa9c),
     IMAGE(0x26081c), IMAGE(0x26159c), IMAGE(0x26231c), IMAGE(0x26309c),
     IMAGE(0x264e1c), IMAGE(0x266b9c)}};
TEXTURE_SET(set_24, 1) = {INIT_NAMES_AND_LIST(set_24), {IMAGE(0x26891c)}};
TEXTURE_SET(set_25, 6) = {INIT_NAMES_AND_LIST(set_25),
                          {IMAGE(0x0eebac), IMAGE(0x10bcac), IMAGE(0x111a2c),
                           IMAGE(0x11c02c), IMAGE(0x11db2c), IMAGE(0x18597c)}};

TextureBinding demo_12_textures[] = {
    BIND(set_00), BIND(set_01), BIND(set_02), BIND(set_03), BIND(set_04),
    BIND(set_05), BIND(set_06), BIND(set_07), BIND(set_08), BIND(set_09),
    BIND(set_10), BIND(set_11), BIND(set_12), BIND(set_13), BIND(set_14),
    BIND(set_15), BIND(set_16), BIND(set_17), BIND(set_18), BIND(set_19),
    BIND(set_20), BIND(set_21), BIND(set_22), BIND(set_23), BIND(set_24),
    BIND(set_25), {0, 0}};
