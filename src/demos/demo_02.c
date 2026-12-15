/* DEMO02.AFS's texture lists */
#include "sets.h"

#define REPEAT_SET_13(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x0d004c)}}
#define REPEAT_SET_14(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x0d5dcc)}}
#define REPEAT_SET_15(id)                                                      \
    TEXTURE_SET(id, 4) = {                                                     \
        INIT_NAMES_AND_LIST(id),                                               \
        {IMAGE(0x0f5dec), IMAGE(0x0d004c), IMAGE(0x0fbb6c), IMAGE(0x0fd8ec)}}
#define REPEAT_SET_16(id)                                                      \
    TEXTURE_SET(id, 17) = {INIT_NAMES_AND_LIST(id),                            \
                           {IMAGE(0x10366c), IMAGE(0x1043ec), IMAGE(0x0f5dec), \
                            IMAGE(0x0d004c), IMAGE(0x10616c), IMAGE(0x107eec), \
                            IMAGE(0x109c6c), IMAGE(0x10f9ec), IMAGE(0x0fbb6c), \
                            IMAGE(0x11176c), IMAGE(0x1134ec), IMAGE(0x11426c), \
                            IMAGE(0x114fec), IMAGE(0x115d6c), IMAGE(0x117aec), \
                            IMAGE(0x11d86c), IMAGE(0x0fd8ec)}}
#define REPEAT_SET_17(id)                                                      \
    TEXTURE_SET(id, 4) = {                                                     \
        INIT_NAMES_AND_LIST(id),                                               \
        {IMAGE(0x11e5ec), IMAGE(0x11f36c), IMAGE(0x1250ec), IMAGE(0x125e6c)}}
#define REPEAT_SET_18(id)                                                      \
    TEXTURE_SET(id, 15) = {                                                    \
        INIT_NAMES_AND_LIST(id),                                               \
        {IMAGE(0x127bec), IMAGE(0x12d96c), IMAGE(0x1336ec), IMAGE(0x13946c),   \
         IMAGE(0x13f1ec), IMAGE(0x115d6c), IMAGE(0x117aec), IMAGE(0x140f6c),   \
         IMAGE(0x141cec), IMAGE(0x142a6c), IMAGE(0x1437ec), IMAGE(0x11f36c),   \
         IMAGE(0x14456c), IMAGE(0x14a2ec), IMAGE(0x15006c)}}
#define REPEAT_SET_19(id)                                                      \
    TEXTURE_SET(id, 3) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x151dec), IMAGE(0x157b6c), IMAGE(0x1598ec)}}
#define REPEAT_SET_20(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x1598ec)}}
#define REPEAT_SET_22(id)                                                      \
    TEXTURE_SET(id, 2) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x15c3b8), IMAGE(0x10366c)}}
#define REPEAT_SET_23(id)                                                      \
    TEXTURE_SET(id, 3) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x15d138), IMAGE(0x15eeb8), IMAGE(0x125e6c)}}
#define REPEAT_SET_24(id)                                                      \
    TEXTURE_SET(id, 2) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x15fc38), IMAGE(0x1598ec)}}
#define REPEAT_SET_26(id)                                                      \
    TEXTURE_SET(id, 6) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x1619b8), IMAGE(0x162738), IMAGE(0x1644b8),  \
                           IMAGE(0x166238), IMAGE(0x167fb8), IMAGE(0x169d38)}}
#define REPEAT_SET_27(id)                                                      \
    TEXTURE_SET(id, 10) = {INIT_NAMES_AND_LIST(id),                            \
                           {IMAGE(0x16a0b8), IMAGE(0x16be38), IMAGE(0x16dbb8), \
                            IMAGE(0x173938), IMAGE(0x1336ec), IMAGE(0x1796b8), \
                            IMAGE(0x15d138), IMAGE(0x17f438), IMAGE(0x1851b8), \
                            IMAGE(0x18af38)}}
#define REPEAT_SET_28(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x18ccb8)}}
#define REPEAT_SET_29(id)                                                      \
    TEXTURE_SET(id, 5) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x19d4d8), IMAGE(0x19f258), IMAGE(0x1a0fd8),  \
                           IMAGE(0x1a1d58), IMAGE(0x1a7ad8)}}
#define REPEAT_SET_30(id)                                                      \
    TEXTURE_SET(id, 4) = {                                                     \
        INIT_NAMES_AND_LIST(id),                                               \
        {IMAGE(0x15c3b8), IMAGE(0x10366c), IMAGE(0x1ad858), IMAGE(0x1af5d8)}}
#define REPEAT_SET_31(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x1ba0a8)}}
#define REPEAT_SET_34(id)                                                      \
    TEXTURE_SET(id, 2) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x1ba0a8), IMAGE(0x1bfe28)}}

COMMON_SET_1(set_00);
COMMON_SET_3(set_01);
COMMON_SET_2(set_02);
COMMON_SET_1(set_03);
COMMON_SET_4(set_04);
COMMON_SET_3(set_05);
COMMON_SET_2(set_06);
COMMON_SET_4(set_07);
COMMON_SET_1(set_08);
COMMON_SET_4(set_09);
COMMON_SET_3(set_10);
COMMON_SET_2(set_11);
COMMON_SET_4(set_12);
REPEAT_SET_13(set_13);
REPEAT_SET_14(set_14);
REPEAT_SET_15(set_15);
REPEAT_SET_16(set_16);
REPEAT_SET_17(set_17);
REPEAT_SET_18(set_18);
REPEAT_SET_19(set_19);
REPEAT_SET_20(set_20);
REPEAT_SET_20(set_21);
REPEAT_SET_22(set_22);
REPEAT_SET_23(set_23);
REPEAT_SET_24(set_24);
REPEAT_SET_24(set_25);
REPEAT_SET_26(set_26);
REPEAT_SET_27(set_27);
REPEAT_SET_28(set_28);
REPEAT_SET_29(set_29);
REPEAT_SET_30(set_30);
REPEAT_SET_31(set_31);
REPEAT_SET_31(set_32);
REPEAT_SET_31(set_33);
REPEAT_SET_34(set_34);
REPEAT_SET_13(set_35);
REPEAT_SET_14(set_36);
REPEAT_SET_15(set_37);
REPEAT_SET_16(set_38);
REPEAT_SET_17(set_39);
REPEAT_SET_18(set_40);
REPEAT_SET_19(set_41);
REPEAT_SET_20(set_42);
REPEAT_SET_20(set_43);
REPEAT_SET_22(set_44);
REPEAT_SET_23(set_45);
REPEAT_SET_24(set_46);
REPEAT_SET_24(set_47);
REPEAT_SET_26(set_48);
REPEAT_SET_27(set_49);
REPEAT_SET_28(set_50);
REPEAT_SET_29(set_51);
REPEAT_SET_30(set_52);
REPEAT_SET_31(set_53);
REPEAT_SET_31(set_54);
REPEAT_SET_31(set_55);
REPEAT_SET_34(set_56);
COMMON_SET_1(set_57);
COMMON_SET_4(set_58);
COMMON_SET_3(set_59);
COMMON_SET_2(set_60);
COMMON_SET_4(set_61);

TextureBinding demo_02_textures[] = {
    BIND(set_00), BIND(set_01), BIND(set_02), BIND(set_03), BIND(set_04),
    BIND(set_05), BIND(set_06), BIND(set_07), BIND(set_08), BIND(set_09),
    BIND(set_10), BIND(set_11), BIND(set_12), BIND(set_13), BIND(set_14),
    BIND(set_15), BIND(set_16), BIND(set_17), BIND(set_18), BIND(set_19),
    BIND(set_20), BIND(set_21), BIND(set_22), BIND(set_23), BIND(set_24),
    BIND(set_25), BIND(set_26), BIND(set_27), BIND(set_28), BIND(set_29),
    BIND(set_30), BIND(set_31), BIND(set_32), BIND(set_33), BIND(set_34),
    BIND(set_35), BIND(set_36), BIND(set_37), BIND(set_38), BIND(set_39),
    BIND(set_40), BIND(set_41), BIND(set_42), BIND(set_43), BIND(set_44),
    BIND(set_45), BIND(set_46), BIND(set_47), BIND(set_48), BIND(set_49),
    BIND(set_50), BIND(set_51), BIND(set_52), BIND(set_53), BIND(set_54),
    BIND(set_55), BIND(set_56), BIND(set_57), BIND(set_58), BIND(set_59),
    BIND(set_60), BIND(set_61), {0, 0}};
