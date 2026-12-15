/* DEMO25.AFS's texture lists */
#include "sets.h"

#define REPEAT_SET_18(id)                                                      \
    TEXTURE_SET(id, 5) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x1e9bac), IMAGE(0x1eb92c), IMAGE(0x1ed6ac),  \
                           IMAGE(0x1ef42c), IMAGE(0x1f11ac)}}
#define REPEAT_SET_24(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x25222c)}}
#define REPEAT_SET_28(id)                                                      \
    TEXTURE_SET(id, 4) = {                                                     \
        INIT_NAMES_AND_LIST(id),                                               \
        {IMAGE(0x26dd2c), IMAGE(0x1e9bac), IMAGE(0x1ef42c), IMAGE(0x1f11ac)}}
#define REPEAT_SET_29(id)                                                      \
    TEXTURE_SET(id, 4) = {                                                     \
        INIT_NAMES_AND_LIST(id),                                               \
        {IMAGE(0x1e9bac), IMAGE(0x1ed6ac), IMAGE(0x1ef42c), IMAGE(0x1f11ac)}}
#define REPEAT_SET_30(id)                                                      \
    TEXTURE_SET(id, 5) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x1e9bac), IMAGE(0x1ed6ac), IMAGE(0x26faac),  \
                           IMAGE(0x1ef42c), IMAGE(0x1f11ac)}}
#define REPEAT_SET_31(id)                                                      \
    TEXTURE_SET(id, 5) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x1e9bac), IMAGE(0x1ed6ac), IMAGE(0x27182c),  \
                           IMAGE(0x1ef42c), IMAGE(0x1f11ac)}}

COMMON_SET_1(set_00);
COMMON_SET_3(set_01);
COMMON_SET_2(set_02);
COMMON_SET_1(set_03);
COMMON_SET_4(set_04);
COMMON_SET_3(set_05);
COMMON_SET_2(set_06);
COMMON_SET_1(set_07);
COMMON_SET_4(set_08);
COMMON_SET_3(set_09);
COMMON_SET_2(set_10);
COMMON_SET_4(set_11);
TEXTURE_SET(set_12, 24) = {
    INIT_NAMES_AND_LIST(set_12),
    {IMAGE(0x0d004c), IMAGE(0x0d1dcc), IMAGE(0x0d2b4c), IMAGE(0x0d88cc),
     IMAGE(0x0de64c), IMAGE(0x0e43cc), IMAGE(0x0ea14c), IMAGE(0x0efecc),
     IMAGE(0x0f5c4c), IMAGE(0x0f79cc), IMAGE(0x0f974c), IMAGE(0x0ff4cc),
     IMAGE(0x10124c), IMAGE(0x106fcc), IMAGE(0x10b7ec), IMAGE(0x11000c),
     IMAGE(0x115d8c), IMAGE(0x117b0c), IMAGE(0x11988c), IMAGE(0x11a60c),
     IMAGE(0x12038c), IMAGE(0x12210c), IMAGE(0x122e8c), IMAGE(0x123c0c)}};
TEXTURE_SET(set_13, 1) = {INIT_NAMES_AND_LIST(set_13), {IMAGE(0x12498c)}};
TEXTURE_SET(set_14, 2) = {INIT_NAMES_AND_LIST(set_14),
                          {IMAGE(0x12a70c), IMAGE(0x13048c)}};
TEXTURE_SET(set_15, 1) = {INIT_NAMES_AND_LIST(set_15), {IMAGE(0x13120c)}};
TEXTURE_SET(set_16, 38) = {
    INIT_NAMES_AND_LIST(set_16),
    {IMAGE(0x136f8c), IMAGE(0x138d0c), IMAGE(0x13aa8c), IMAGE(0x13c80c),
     IMAGE(0x13e58c), IMAGE(0x14430c), IMAGE(0x14508c), IMAGE(0x145e0c),
     IMAGE(0x14618c), IMAGE(0x14bf0c), IMAGE(0x151c8c), IMAGE(0x157a0c),
     IMAGE(0x15978c), IMAGE(0x15b50c), IMAGE(0x15d28c), IMAGE(0x15f00c),
     IMAGE(0x160d8c), IMAGE(0x162b0c), IMAGE(0x17888c), IMAGE(0x17e60c),
     IMAGE(0x18438c), IMAGE(0x18610c), IMAGE(0x187e8c), IMAGE(0x189c0c),
     IMAGE(0x18b98c), IMAGE(0x18d70c), IMAGE(0x18f48c), IMAGE(0x19120c),
     IMAGE(0x192f8c), IMAGE(0x194d0c), IMAGE(0x19aa8c), IMAGE(0x1daaac),
     IMAGE(0x1dc82c), IMAGE(0x1de5ac), IMAGE(0x1e032c), IMAGE(0x1e20ac),
     IMAGE(0x162b0c), IMAGE(0x18438c)}};
TEXTURE_SET(set_17, 1) = {INIT_NAMES_AND_LIST(set_17), {IMAGE(0x1e3e2c)}};
REPEAT_SET_18(set_18);
REPEAT_SET_18(set_19);
TEXTURE_SET(set_20, 1) = {INIT_NAMES_AND_LIST(set_20), {IMAGE(0x1f152c)}};
TEXTURE_SET(set_21, 9) = {INIT_NAMES_AND_LIST(set_21),
                          {IMAGE(0x1f72ac), IMAGE(0x1f762c), IMAGE(0x1e9bac),
                           IMAGE(0x1ed6ac), IMAGE(0x20d3ac), IMAGE(0x21312c),
                           IMAGE(0x218eac), IMAGE(0x21ec2c), IMAGE(0x1f11ac)}};
TEXTURE_SET(set_22, 4) = {
    INIT_NAMES_AND_LIST(set_22),
    {IMAGE(0x20d3ac), IMAGE(0x21312c), IMAGE(0x218eac), IMAGE(0x21ec2c)}};
TEXTURE_SET(set_23, 3) = {INIT_NAMES_AND_LIST(set_23),
                          {IMAGE(0x2209ac), IMAGE(0x23672c), IMAGE(0x24c4ac)}};
REPEAT_SET_24(set_24);
REPEAT_SET_24(set_25);
REPEAT_SET_24(set_26);
TEXTURE_SET(set_27, 1) = {INIT_NAMES_AND_LIST(set_27), {IMAGE(0x267fac)}};
REPEAT_SET_28(set_28);
REPEAT_SET_29(set_29);
REPEAT_SET_30(set_30);
REPEAT_SET_31(set_31);
REPEAT_SET_31(set_32);
REPEAT_SET_30(set_33);
REPEAT_SET_28(set_34);
REPEAT_SET_30(set_35);
REPEAT_SET_31(set_36);
REPEAT_SET_28(set_37);
REPEAT_SET_18(set_38);
REPEAT_SET_29(set_39);
COMMON_SET_1(set_40);
COMMON_SET_1(set_41);
COMMON_SET_4(set_42);
COMMON_SET_3(set_43);
COMMON_SET_2(set_44);
COMMON_SET_4(set_45);
COMMON_SET_2(set_46);
COMMON_SET_1(set_47);
COMMON_SET_4(set_48);
COMMON_SET_4(set_49);
COMMON_SET_3(set_50);
COMMON_SET_2(set_51);
COMMON_SET_4(set_52);

TextureBinding demo_25_textures[] = {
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
    BIND(set_50), BIND(set_51), BIND(set_52), {0, 0}};
