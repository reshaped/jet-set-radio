/* DEMO13.AFS's texture lists */
#include "sets.h"

#define REPEAT_SET_07(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x0d004c)}}

COMMON_SET_1(set_00);
COMMON_SET_3(set_01);
COMMON_SET_2(set_02);
COMMON_SET_1(set_03);
COMMON_SET_4(set_04);
COMMON_SET_3(set_05);
COMMON_SET_2(set_06);
REPEAT_SET_07(set_07);
TEXTURE_SET(set_08, 4) = {
    INIT_NAMES_AND_LIST(set_08),
    {IMAGE(0x0e086c), IMAGE(0x0e65ec), IMAGE(0x0e836c), IMAGE(0x0e086c)}};
TEXTURE_SET(set_09, 36) = {
    INIT_NAMES_AND_LIST(set_09),
    {IMAGE(0x0e90ec), IMAGE(0x0e9e6c), IMAGE(0x0eabec), IMAGE(0x0eb96c),
     IMAGE(0x0ec6ec), IMAGE(0x0ed46c), IMAGE(0x0ee1ec), IMAGE(0x0eef6c),
     IMAGE(0x0efcec), IMAGE(0x0f0a6c), IMAGE(0x0f67ec), IMAGE(0x0fc56c),
     IMAGE(0x0fd2ec), IMAGE(0x0fe06c), IMAGE(0x0fedec), IMAGE(0x0ffb6c),
     IMAGE(0x1008ec), IMAGE(0x10666c), IMAGE(0x10c3ec), IMAGE(0x11216c),
     IMAGE(0x113eec), IMAGE(0x119c6c), IMAGE(0x11b9ec), IMAGE(0x12176c),
     IMAGE(0x125f8c), IMAGE(0x12a7ac), IMAGE(0x13052c), IMAGE(0x1362ac),
     IMAGE(0x13802c), IMAGE(0x139dac), IMAGE(0x13bb2c), IMAGE(0x13c8ac),
     IMAGE(0x14262c), IMAGE(0x1443ac), IMAGE(0x14512c), IMAGE(0x145eac)}};
REPEAT_SET_07(set_10);
TEXTURE_SET(set_11, 1) = {INIT_NAMES_AND_LIST(set_11), {IMAGE(0x0e086c)}};
TEXTURE_SET(set_12, 97) = {
    INIT_NAMES_AND_LIST(set_12),
    {IMAGE(0x146c2c), IMAGE(0x14c9ac), IMAGE(0x14e72c), IMAGE(0x1504ac),
     IMAGE(0x15222c), IMAGE(0x153fac), IMAGE(0x159d2c), IMAGE(0x15faac),
     IMAGE(0x16582c), IMAGE(0x0efcec), IMAGE(0x16b5ac), IMAGE(0x17132c),
     IMAGE(0x0f0a6c), IMAGE(0x1770ac), IMAGE(0x17ce2c), IMAGE(0x182bac),
     IMAGE(0x18892c), IMAGE(0x18e6ac), IMAGE(0x1008ec), IMAGE(0x10666c),
     IMAGE(0x19442c), IMAGE(0x1951ac), IMAGE(0x195f2c), IMAGE(0x19bcac),
     IMAGE(0x19da2c), IMAGE(0x1a37ac), IMAGE(0x1a952c), IMAGE(0x1aa2ac),
     IMAGE(0x1ab02c), IMAGE(0x1abdac), IMAGE(0x1acb2c), IMAGE(0x1ad8ac),
     IMAGE(0x1ae62c), IMAGE(0x1b43ac), IMAGE(0x1b612c), IMAGE(0x1b7eac),
     IMAGE(0x1bdc2c), IMAGE(0x1c39ac), IMAGE(0x1c572c), IMAGE(0x1c74ac),
     IMAGE(0x1cd22c), IMAGE(0x11216c), IMAGE(0x1cefac), IMAGE(0x1d0d2c),
     IMAGE(0x1d1aac), IMAGE(0x1d782c), IMAGE(0x1d95ac), IMAGE(0x1db32c),
     IMAGE(0x1dd0ac), IMAGE(0x119c6c), IMAGE(0x1e2e2c), IMAGE(0x1e4bac),
     IMAGE(0x1e592c), IMAGE(0x1e66ac), IMAGE(0x1e742c), IMAGE(0x1e91ac),
     IMAGE(0x1eef2c), IMAGE(0x1efcac), IMAGE(0x1f0a2c), IMAGE(0x1f17ac),
     IMAGE(0x1f252c), IMAGE(0x1f32ac), IMAGE(0x1f402c), IMAGE(0x1f5dac),
     IMAGE(0x1fbb2c), IMAGE(0x2018ac), IMAGE(0x20762c), IMAGE(0x20d3ac),
     IMAGE(0x20f12c), IMAGE(0x210eac), IMAGE(0x212c2c), IMAGE(0x2189ac),
     IMAGE(0x21e72c), IMAGE(0x2244ac), IMAGE(0x22a22c), IMAGE(0x22ffac),
     IMAGE(0x235d2c), IMAGE(0x23baac), IMAGE(0x24182c), IMAGE(0x2475ac),
     IMAGE(0x24832c), IMAGE(0x24e0ac), IMAGE(0x24fe2c), IMAGE(0x251bac),
     IMAGE(0x25792c), IMAGE(0x1443ac), IMAGE(0x14512c), IMAGE(0x25d6ac),
     IMAGE(0x25e42c), IMAGE(0x2641ac), IMAGE(0x265f2c), IMAGE(0x267cac),
     IMAGE(0x269a2c), IMAGE(0x26b7ac), IMAGE(0x27152c), IMAGE(0x2772ac),
     IMAGE(0x1770ac)}};
COMMON_SET_1(set_13);
COMMON_SET_4(set_14);
COMMON_SET_3(set_15);
COMMON_SET_2(set_16);
COMMON_SET_4(set_17);

TextureBinding demo_13_textures[] = {
    BIND(set_00), BIND(set_01), BIND(set_02), BIND(set_03), BIND(set_04),
    BIND(set_05), BIND(set_06), BIND(set_07), BIND(set_08), BIND(set_09),
    BIND(set_10), BIND(set_11), BIND(set_12), BIND(set_13), BIND(set_14),
    BIND(set_15), BIND(set_16), BIND(set_17), {0, 0}};
