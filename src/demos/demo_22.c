/* DEMO22.AFS's texture lists */
#include "sets.h"

#define REPEAT_SET_08(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x0d332c)}}
#define REPEAT_SET_12(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x0d3b4c)}}
#define REPEAT_SET_15(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x0d98cc)}}
#define REPEAT_SET_24(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x0df64c)}}

COMMON_SET_1(set_00);
COMMON_SET_3(set_01);
COMMON_SET_2(set_02);
COMMON_SET_1(set_03);
COMMON_SET_3(set_04);
COMMON_SET_2(set_05);
COMMON_SET_1(set_06);
TEXTURE_SET(set_07, 2) = {INIT_NAMES_AND_LIST(set_07),
                          {IMAGE(0x0cf82c), IMAGE(0x0d15ac)}};
REPEAT_SET_08(set_08);
COMMON_SET_3(set_09);
COMMON_SET_2(set_10);
REPEAT_SET_08(set_11);
REPEAT_SET_12(set_12);
REPEAT_SET_12(set_13);
REPEAT_SET_12(set_14);
REPEAT_SET_15(set_15);
REPEAT_SET_15(set_16);
REPEAT_SET_15(set_17);
REPEAT_SET_15(set_18);
REPEAT_SET_15(set_19);
REPEAT_SET_15(set_20);
REPEAT_SET_15(set_21);
REPEAT_SET_15(set_22);
REPEAT_SET_15(set_23);
REPEAT_SET_24(set_24);
TEXTURE_SET(set_25, 48) = {
    INIT_NAMES_AND_LIST(set_25),
    {IMAGE(0x0efe6c), IMAGE(0x0f5bec), IMAGE(0x0fb96c), IMAGE(0x0fc6ec),
     IMAGE(0x10246c), IMAGE(0x1081ec), IMAGE(0x10df6c), IMAGE(0x113cec),
     IMAGE(0x119a6c), IMAGE(0x11f7ec), IMAGE(0x12056c), IMAGE(0x1262ec),
     IMAGE(0x12806c), IMAGE(0x12ddec), IMAGE(0x133b6c), IMAGE(0x1398ec),
     IMAGE(0x13f66c), IMAGE(0x1413ec), IMAGE(0x14716c), IMAGE(0x148eec),
     IMAGE(0x14ac6c), IMAGE(0x1509ec), IMAGE(0x15276c), IMAGE(0x1544ec),
     IMAGE(0x15626c), IMAGE(0x157fec), IMAGE(0x159d6c), IMAGE(0x15aaec),
     IMAGE(0x15b86c), IMAGE(0x15c5ec), IMAGE(0x15d36c), IMAGE(0x15e0ec),
     IMAGE(0x15fe6c), IMAGE(0x165bec), IMAGE(0x16b96c), IMAGE(0x16d6ec),
     IMAGE(0x16f46c), IMAGE(0x1711ec), IMAGE(0x176f6c), IMAGE(0x17ccec),
     IMAGE(0x182a6c), IMAGE(0x1887ec), IMAGE(0x18e56c), IMAGE(0x1942ec),
     IMAGE(0x19a06c), IMAGE(0x19fdec), IMAGE(0x1a5b6c), IMAGE(0x1a78ec)}};
REPEAT_SET_15(set_26);
REPEAT_SET_15(set_27);
REPEAT_SET_15(set_28);
TEXTURE_SET(set_29, 4) = {
    INIT_NAMES_AND_LIST(set_29),
    {IMAGE(0x1a966c), IMAGE(0x1ab3ec), IMAGE(0x1b116c), IMAGE(0x1b6eec)}};
TEXTURE_SET(set_30, 35) = {
    INIT_NAMES_AND_LIST(set_30),
    {IMAGE(0x1bcc6c), IMAGE(0x1c29ec), IMAGE(0x1c876c), IMAGE(0x1ce4ec),
     IMAGE(0x1d426c), IMAGE(0x1d45ec), IMAGE(0x1d536c), IMAGE(0x1d56ec),
     IMAGE(0x1d57ec), IMAGE(0x1d5b6c), IMAGE(0x1db8ec), IMAGE(0x1e166c),
     IMAGE(0x1e19ec), IMAGE(0x1e776c), IMAGE(0x1e7aec), IMAGE(0x1ed86c),
     IMAGE(0x0efe6c), IMAGE(0x0f5bec), IMAGE(0x0fb96c), IMAGE(0x0fc6ec),
     IMAGE(0x10246c), IMAGE(0x1081ec), IMAGE(0x10df6c), IMAGE(0x1f35ec),
     IMAGE(0x1f936c), IMAGE(0x1ff0ec), IMAGE(0x1ff46c), IMAGE(0x119a6c),
     IMAGE(0x1ff7ec), IMAGE(0x20556c), IMAGE(0x2058ec), IMAGE(0x20666c),
     IMAGE(0x20c3ec), IMAGE(0x21216c), IMAGE(0x213eec)}};
TEXTURE_SET(set_31, 4) = {
    INIT_NAMES_AND_LIST(set_31),
    {IMAGE(0x219c6c), IMAGE(0x21b9ec), IMAGE(0x21d76c), IMAGE(0x21f4ec)}};
REPEAT_SET_24(set_32);
TEXTURE_SET(set_33, 10) = {INIT_NAMES_AND_LIST(set_33),
                           {IMAGE(0x12056c), IMAGE(0x1262ec), IMAGE(0x12806c),
                            IMAGE(0x22126c), IMAGE(0x15626c), IMAGE(0x157fec),
                            IMAGE(0x226fec), IMAGE(0x228d6c), IMAGE(0x22eaec),
                            IMAGE(0x22f86c)}};
REPEAT_SET_15(set_34);
REPEAT_SET_15(set_35);
REPEAT_SET_15(set_36);
REPEAT_SET_15(set_37);
REPEAT_SET_15(set_38);
COMMON_SET_1(set_39);
COMMON_SET_3(set_40);
COMMON_SET_2(set_41);
COMMON_SET_1(set_42);
COMMON_SET_1(set_43);
REPEAT_SET_08(set_44);
COMMON_SET_3(set_45);
COMMON_SET_2(set_46);
REPEAT_SET_08(set_47);

TextureBinding demo_22_textures[] = {
    BIND(set_00), BIND(set_01), BIND(set_02), BIND(set_03), BIND(set_04),
    BIND(set_05), BIND(set_06), BIND(set_07), BIND(set_08), BIND(set_09),
    BIND(set_10), BIND(set_11), BIND(set_12), BIND(set_13), BIND(set_14),
    BIND(set_15), BIND(set_16), BIND(set_17), BIND(set_18), BIND(set_19),
    BIND(set_20), BIND(set_21), BIND(set_22), BIND(set_23), BIND(set_24),
    BIND(set_25), BIND(set_26), BIND(set_27), BIND(set_28), BIND(set_29),
    BIND(set_30), BIND(set_31), BIND(set_32), BIND(set_33), BIND(set_34),
    BIND(set_35), BIND(set_36), BIND(set_37), BIND(set_38), BIND(set_39),
    BIND(set_40), BIND(set_41), BIND(set_42), BIND(set_43), BIND(set_44),
    BIND(set_45), BIND(set_46), BIND(set_47), {0, 0}};
