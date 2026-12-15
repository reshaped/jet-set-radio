/* DEMO23.AFS's texture lists */
#include "sets.h"

#define REPEAT_SET_17(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x2029fc)}}

COMMON_SET_1(set_00);
COMMON_SET_3(set_01);
COMMON_SET_2(set_02);
COMMON_SET_1(set_03);
COMMON_SET_3(set_04);
COMMON_SET_2(set_05);
TEXTURE_SET(set_06, 82) = {
    INIT_NAMES_AND_LIST(set_06),
    {IMAGE(0x0cf82c), IMAGE(0x0d05ac), IMAGE(0x0d232c), IMAGE(0x0d40ac),
     IMAGE(0x0d5e2c), IMAGE(0x0d61ac), IMAGE(0x0d652c), IMAGE(0x0d68ac),
     IMAGE(0x0d6c2c), IMAGE(0x0dc9ac), IMAGE(0x0dcd2c), IMAGE(0x0deaac),
     IMAGE(0x0e082c), IMAGE(0x0e15ac), IMAGE(0x0e232c), IMAGE(0x0e40ac),
     IMAGE(0x0e5e2c), IMAGE(0x0e7bac), IMAGE(0x0e992c), IMAGE(0x0eb6ac),
     IMAGE(0x0ed42c), IMAGE(0x0f31ac), IMAGE(0x0f8f2c), IMAGE(0x0f9cac),
     IMAGE(0x0fa02c), IMAGE(0x0ffdac), IMAGE(0x101b2c), IMAGE(0x1038ac),
     IMAGE(0x10562c), IMAGE(0x1073ac), IMAGE(0x10912c), IMAGE(0x10aeac),
     IMAGE(0x10cc2c), IMAGE(0x10e9ac), IMAGE(0x11472c), IMAGE(0x1164ac),
     IMAGE(0x11722c), IMAGE(0x118fac), IMAGE(0x11ed2c), IMAGE(0x124aac),
     IMAGE(0x12a82c), IMAGE(0x1305ac), IMAGE(0x13632c), IMAGE(0x13c0ac),
     IMAGE(0x141e2c), IMAGE(0x147bac), IMAGE(0x14892c), IMAGE(0x1496ac),
     IMAGE(0x14b42c), IMAGE(0x14b4fc), IMAGE(0x14c27c), IMAGE(0x14c37c),
     IMAGE(0x14c6fc), IMAGE(0x14e47c), IMAGE(0x1501fc), IMAGE(0x150f7c),
     IMAGE(0x156cfc), IMAGE(0x15ca7c), IMAGE(0x1727fc), IMAGE(0x18857c),
     IMAGE(0x19e2fc), IMAGE(0x1a007c), IMAGE(0x1a1dfc), IMAGE(0x1a3b7c),
     IMAGE(0x1a58fc), IMAGE(0x1a767c), IMAGE(0x1a93fc), IMAGE(0x1af17c),
     IMAGE(0x1afefc), IMAGE(0x1afffc), IMAGE(0x1b1d7c), IMAGE(0x1b3afc),
     IMAGE(0x1b587c), IMAGE(0x1b75fc), IMAGE(0x1b937c), IMAGE(0x1bb0fc),
     IMAGE(0x1bce7c), IMAGE(0x1bebfc), IMAGE(0x1c097c), IMAGE(0x1c26fc),
     IMAGE(0x1c447c), IMAGE(0x1c61fc)}};
TEXTURE_SET(set_07, 1) = {INIT_NAMES_AND_LIST(set_07), {IMAGE(0x1c657c)}};
TEXTURE_SET(set_08, 1) = {INIT_NAMES_AND_LIST(set_08), {IMAGE(0x1c72fc)}};
TEXTURE_SET(set_09, 1) = {INIT_NAMES_AND_LIST(set_09), {IMAGE(0x1c807c)}};
TEXTURE_SET(set_10, 11) = {INIT_NAMES_AND_LIST(set_10),
                           {IMAGE(0x14c37c), IMAGE(0x14e47c), IMAGE(0x1c8dfc),
                            IMAGE(0x1cab7c), IMAGE(0x1caefc), IMAGE(0x1cbc7c),
                            IMAGE(0x1cbffc), IMAGE(0x1cdd7c), IMAGE(0x1ce0fc),
                            IMAGE(0x1ce47c), IMAGE(0x1ce7fc)}};
TEXTURE_SET(set_11, 10) = {INIT_NAMES_AND_LIST(set_11),
                           {IMAGE(0x14c6fc), IMAGE(0x1501fc), IMAGE(0x1d057c),
                            IMAGE(0x1d62fc), IMAGE(0x1dc07c), IMAGE(0x1e1dfc),
                            IMAGE(0x1e2b7c), IMAGE(0x1e38fc), IMAGE(0x1cbffc),
                            IMAGE(0x1e467c)}};
TEXTURE_SET(set_12, 1) = {INIT_NAMES_AND_LIST(set_12), {IMAGE(0x1e53fc)}};
TEXTURE_SET(set_13, 1) = {INIT_NAMES_AND_LIST(set_13), {IMAGE(0x1e617c)}};
TEXTURE_SET(set_14, 1) = {INIT_NAMES_AND_LIST(set_14), {IMAGE(0x1e6efc)}};
TEXTURE_SET(set_15, 1) = {INIT_NAMES_AND_LIST(set_15), {IMAGE(0x1fcc7c)}};
COMMON_SET_1(set_16);
REPEAT_SET_17(set_17);
COMMON_SET_3(set_18);
COMMON_SET_2(set_19);
REPEAT_SET_17(set_20);
COMMON_SET_1(set_21);
COMMON_SET_1(set_22);
REPEAT_SET_17(set_23);
COMMON_SET_3(set_24);
COMMON_SET_2(set_25);
REPEAT_SET_17(set_26);

TextureBinding demo_23_textures[] = {
    BIND(set_00), BIND(set_01), BIND(set_02), BIND(set_03), BIND(set_04),
    BIND(set_05), BIND(set_06), BIND(set_07), BIND(set_08), BIND(set_09),
    BIND(set_10), BIND(set_11), BIND(set_12), BIND(set_13), BIND(set_14),
    BIND(set_15), BIND(set_16), BIND(set_17), BIND(set_18), BIND(set_19),
    BIND(set_20), BIND(set_21), BIND(set_22), BIND(set_23), BIND(set_24),
    BIND(set_25), BIND(set_26), {0, 0}};
