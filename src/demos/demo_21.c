/* DEMO21.AFS's texture lists */
#include "sets.h"

#define REPEAT_SET_00(id)                                                      \
    TEXTURE_SET(id, 5) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x000000), IMAGE(0x010020), IMAGE(0x015da0),  \
                           IMAGE(0x01a5c0), IMAGE(0x020340)}}
#define REPEAT_SET_01(id)                                                      \
    TEXTURE_SET(id, 8) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x000000), IMAGE(0x010020), IMAGE(0x030360),  \
                           IMAGE(0x0310e0), IMAGE(0x036e60), IMAGE(0x03ae80),  \
                           IMAGE(0x03bc00), IMAGE(0x03c980)}}
#define REPEAT_SET_02(id)                                                      \
    TEXTURE_SET(id, 4) = {                                                     \
        INIT_NAMES_AND_LIST(id),                                               \
        {IMAGE(0x0310e0), IMAGE(0x042700), IMAGE(0x043480), IMAGE(0x044200)}}
#define REPEAT_SET_05(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x061e00)}}
#define REPEAT_SET_16(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x107400)}}
#define REPEAT_SET_22(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x2312a0)}}
#define REPEAT_SET_29(id)                                                      \
    TEXTURE_SET(id, 5) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x2a46c0), IMAGE(0x2a6440), IMAGE(0x2a81c0),  \
                           IMAGE(0x2a9f40), IMAGE(0x2abcc0)}}
#define REPEAT_SET_35(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x2ccfc0)}}
#define REPEAT_SET_38(id)                                                      \
    TEXTURE_SET(id, 4) = {                                                     \
        INIT_NAMES_AND_LIST(id),                                               \
        {IMAGE(0x2e2d40), IMAGE(0x2a46c0), IMAGE(0x2a9f40), IMAGE(0x2abcc0)}}
#define REPEAT_SET_39(id)                                                      \
    TEXTURE_SET(id, 4) = {                                                     \
        INIT_NAMES_AND_LIST(id),                                               \
        {IMAGE(0x2a46c0), IMAGE(0x2a81c0), IMAGE(0x2a9f40), IMAGE(0x2abcc0)}}
#define REPEAT_SET_40(id)                                                      \
    TEXTURE_SET(id, 5) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x2a46c0), IMAGE(0x2a81c0), IMAGE(0x2e4ac0),  \
                           IMAGE(0x2a9f40), IMAGE(0x2abcc0)}}
#define REPEAT_SET_41(id)                                                      \
    TEXTURE_SET(id, 5) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x2a46c0), IMAGE(0x2a81c0), IMAGE(0x2e6840),  \
                           IMAGE(0x2a9f40), IMAGE(0x2abcc0)}}

REPEAT_SET_00(set_00);
REPEAT_SET_01(set_01);
REPEAT_SET_02(set_02);
REPEAT_SET_00(set_03);
TEXTURE_SET(set_04, 3) = {INIT_NAMES_AND_LIST(set_04),
                          {IMAGE(0x044580), IMAGE(0x04a300), IMAGE(0x04c080)}};
REPEAT_SET_05(set_05);
REPEAT_SET_01(set_06);
REPEAT_SET_02(set_07);
REPEAT_SET_05(set_08);
TEXTURE_SET(set_09, 32) = {
    INIT_NAMES_AND_LIST(set_09),
    {IMAGE(0x062620), IMAGE(0x0683a0), IMAGE(0x06e120), IMAGE(0x073ea0),
     IMAGE(0x079c20), IMAGE(0x079fa0), IMAGE(0x07ad20), IMAGE(0x07b0a0),
     IMAGE(0x07b1a0), IMAGE(0x07b520), IMAGE(0x0812a0), IMAGE(0x087020),
     IMAGE(0x0873a0), IMAGE(0x08d120), IMAGE(0x08d4a0), IMAGE(0x093220),
     IMAGE(0x098fa0), IMAGE(0x099d20), IMAGE(0x09faa0), IMAGE(0x0a5820),
     IMAGE(0x0ab5a0), IMAGE(0x0b1320), IMAGE(0x0b70a0), IMAGE(0x0bce20),
     IMAGE(0x0bd1a0), IMAGE(0x0bd520), IMAGE(0x0c32a0), IMAGE(0x0c9020),
     IMAGE(0x0c93a0), IMAGE(0x0cf120), IMAGE(0x0d4ea0), IMAGE(0x0d6c20)}};
TEXTURE_SET(set_10, 4) = {
    INIT_NAMES_AND_LIST(set_10),
    {IMAGE(0x0dc9a0), IMAGE(0x0de720), IMAGE(0x0e04a0), IMAGE(0x0e2220)}};
TEXTURE_SET(set_11, 2) = {INIT_NAMES_AND_LIST(set_11),
                          {IMAGE(0x0e3fa0), IMAGE(0x0e5d20)}};
TEXTURE_SET(set_12, 6) = {INIT_NAMES_AND_LIST(set_12),
                          {IMAGE(0x0e6aa0), IMAGE(0x0ec820), IMAGE(0x0ee5a0),
                           IMAGE(0x0f4320), IMAGE(0x0f60a0), IMAGE(0x0f7e20)}};
TEXTURE_SET(set_13, 1) = {INIT_NAMES_AND_LIST(set_13), {IMAGE(0x0f9ba0)}};
TEXTURE_SET(set_14, 1) = {INIT_NAMES_AND_LIST(set_14), {IMAGE(0x0fe3c0)}};
TEXTURE_SET(set_15, 1) = {INIT_NAMES_AND_LIST(set_15), {IMAGE(0x102be0)}};
REPEAT_SET_16(set_16);
REPEAT_SET_16(set_17);
TEXTURE_SET(set_18, 1) = {INIT_NAMES_AND_LIST(set_18), {IMAGE(0x10d180)}};
TEXTURE_SET(set_19, 1) = {INIT_NAMES_AND_LIST(set_19), {IMAGE(0x112f00)}};
TEXTURE_SET(set_20, 82) = {
    INIT_NAMES_AND_LIST(set_20),
    {IMAGE(0x0683a0), IMAGE(0x0dc9a0), IMAGE(0x123720), IMAGE(0x1294a0),
     IMAGE(0x08d4a0), IMAGE(0x093220), IMAGE(0x098fa0), IMAGE(0x099d20),
     IMAGE(0x09faa0), IMAGE(0x0a5820), IMAGE(0x0ab5a0), IMAGE(0x12f220),
     IMAGE(0x134fa0), IMAGE(0x13ad20), IMAGE(0x140aa0), IMAGE(0x0bd520),
     IMAGE(0x0c32a0), IMAGE(0x146820), IMAGE(0x1475a0), IMAGE(0x148320),
     IMAGE(0x14e0a0), IMAGE(0x0e6aa0), IMAGE(0x0ec820), IMAGE(0x14ee20),
     IMAGE(0x154ba0), IMAGE(0x15a920), IMAGE(0x1606a0), IMAGE(0x166420),
     IMAGE(0x1681a0), IMAGE(0x169f20), IMAGE(0x16fca0), IMAGE(0x171a20),
     IMAGE(0x1737a0), IMAGE(0x175520), IMAGE(0x1772a0), IMAGE(0x178020),
     IMAGE(0x17dda0), IMAGE(0x17fb20), IMAGE(0x1818a0), IMAGE(0x183620),
     IMAGE(0x0f4320), IMAGE(0x0f60a0), IMAGE(0x1893a0), IMAGE(0x18a120),
     IMAGE(0x18aea0), IMAGE(0x18bc20), IMAGE(0x18d9a0), IMAGE(0x193720),
     IMAGE(0x1944a0), IMAGE(0x195220), IMAGE(0x195fa0), IMAGE(0x196d20),
     IMAGE(0x197aa0), IMAGE(0x198820), IMAGE(0x19a5a0), IMAGE(0x1a0320),
     IMAGE(0x1a60a0), IMAGE(0x1abe20), IMAGE(0x1adba0), IMAGE(0x1af920),
     IMAGE(0x1b16a0), IMAGE(0x1b7420), IMAGE(0x1bd1a0), IMAGE(0x1c2f20),
     IMAGE(0x1c8ca0), IMAGE(0x1cea20), IMAGE(0x1d47a0), IMAGE(0x1da520),
     IMAGE(0x1e02a0), IMAGE(0x1e6020), IMAGE(0x1e6da0), IMAGE(0x1e8b20),
     IMAGE(0x0cf120), IMAGE(0x0d4ea0), IMAGE(0x1ea8a0), IMAGE(0x1ec620),
     IMAGE(0x1ee3a0), IMAGE(0x1f0120), IMAGE(0x1f1ea0), IMAGE(0x1f3c20),
     IMAGE(0x1f99a0), IMAGE(0x1ff720)}};
TEXTURE_SET(set_21, 55) = {
    INIT_NAMES_AND_LIST(set_21),
    {IMAGE(0x0683a0), IMAGE(0x0dc9a0), IMAGE(0x0de720), IMAGE(0x1294a0),
     IMAGE(0x08d4a0), IMAGE(0x099d20), IMAGE(0x0a5820), IMAGE(0x0ab5a0),
     IMAGE(0x2054a0), IMAGE(0x12f220), IMAGE(0x134fa0), IMAGE(0x13ad20),
     IMAGE(0x20b220), IMAGE(0x140aa0), IMAGE(0x210fa0), IMAGE(0x0bd520),
     IMAGE(0x0c32a0), IMAGE(0x146820), IMAGE(0x1475a0), IMAGE(0x216d20),
     IMAGE(0x21caa0), IMAGE(0x14e0a0), IMAGE(0x21e820), IMAGE(0x21f5a0),
     IMAGE(0x0e6aa0), IMAGE(0x15a920), IMAGE(0x169f20), IMAGE(0x171a20),
     IMAGE(0x1737a0), IMAGE(0x178020), IMAGE(0x17fb20), IMAGE(0x1818a0),
     IMAGE(0x183620), IMAGE(0x18bc20), IMAGE(0x18d9a0), IMAGE(0x1944a0),
     IMAGE(0x195fa0), IMAGE(0x196d20), IMAGE(0x1a0320), IMAGE(0x1b7420),
     IMAGE(0x1c2f20), IMAGE(0x1d47a0), IMAGE(0x220320), IMAGE(0x1e6020),
     IMAGE(0x2220a0), IMAGE(0x1e6da0), IMAGE(0x1e8b20), IMAGE(0x222e20),
     IMAGE(0x0cf120), IMAGE(0x228ba0), IMAGE(0x229920), IMAGE(0x22b6a0),
     IMAGE(0x22d420), IMAGE(0x22f1a0), IMAGE(0x230f20)}};
REPEAT_SET_22(set_22);
REPEAT_SET_22(set_23);
REPEAT_SET_22(set_24);
REPEAT_SET_22(set_25);
REPEAT_SET_22(set_26);
REPEAT_SET_22(set_27);
TEXTURE_SET(set_28, 38) = {
    INIT_NAMES_AND_LIST(set_28),
    {IMAGE(0x237020), IMAGE(0x238da0), IMAGE(0x23ab20), IMAGE(0x23c8a0),
     IMAGE(0x23e620), IMAGE(0x2443a0), IMAGE(0x245120), IMAGE(0x245ea0),
     IMAGE(0x246220), IMAGE(0x24bfa0), IMAGE(0x251d20), IMAGE(0x257aa0),
     IMAGE(0x259820), IMAGE(0x25b5a0), IMAGE(0x25d320), IMAGE(0x25f0a0),
     IMAGE(0x260e20), IMAGE(0x262ba0), IMAGE(0x278920), IMAGE(0x27e6a0),
     IMAGE(0x284420), IMAGE(0x2861a0), IMAGE(0x287f20), IMAGE(0x289ca0),
     IMAGE(0x28ba20), IMAGE(0x28d7a0), IMAGE(0x28f520), IMAGE(0x2912a0),
     IMAGE(0x293020), IMAGE(0x294da0), IMAGE(0x29ab20), IMAGE(0x29b340),
     IMAGE(0x29d0c0), IMAGE(0x29ee40), IMAGE(0x2a0bc0), IMAGE(0x2a2940),
     IMAGE(0x262ba0), IMAGE(0x284420)}};
REPEAT_SET_29(set_29);
REPEAT_SET_29(set_30);
TEXTURE_SET(set_31, 1) = {INIT_NAMES_AND_LIST(set_31), {IMAGE(0x2ac040)}};
TEXTURE_SET(set_32, 8) = {INIT_NAMES_AND_LIST(set_32),
                          {IMAGE(0x2b1dc0), IMAGE(0x2a46c0), IMAGE(0x2a81c0),
                           IMAGE(0x2b2140), IMAGE(0x2b7ec0), IMAGE(0x2bdc40),
                           IMAGE(0x2c39c0), IMAGE(0x2abcc0)}};
TEXTURE_SET(set_33, 4) = {
    INIT_NAMES_AND_LIST(set_33),
    {IMAGE(0x2b2140), IMAGE(0x2b7ec0), IMAGE(0x2bdc40), IMAGE(0x2c39c0)}};
TEXTURE_SET(set_34, 3) = {INIT_NAMES_AND_LIST(set_34),
                          {IMAGE(0x2c5740), IMAGE(0x2c64c0), IMAGE(0x2c7240)}};
REPEAT_SET_35(set_35);
REPEAT_SET_35(set_36);
REPEAT_SET_35(set_37);
REPEAT_SET_38(set_38);
REPEAT_SET_39(set_39);
REPEAT_SET_40(set_40);
REPEAT_SET_41(set_41);
REPEAT_SET_41(set_42);
REPEAT_SET_40(set_43);
REPEAT_SET_38(set_44);
REPEAT_SET_40(set_45);
REPEAT_SET_41(set_46);
REPEAT_SET_38(set_47);
REPEAT_SET_29(set_48);
REPEAT_SET_39(set_49);
TEXTURE_SET(set_50, 27) = {
    INIT_NAMES_AND_LIST(set_50),
    {IMAGE(0x099d20), IMAGE(0x14e0a0), IMAGE(0x0e6aa0), IMAGE(0x0ec820),
     IMAGE(0x14ee20), IMAGE(0x154ba0), IMAGE(0x15a920), IMAGE(0x1606a0),
     IMAGE(0x166420), IMAGE(0x169f20), IMAGE(0x16fca0), IMAGE(0x171a20),
     IMAGE(0x0f4320), IMAGE(0x0f60a0), IMAGE(0x18aea0), IMAGE(0x198820),
     IMAGE(0x1a60a0), IMAGE(0x1abe20), IMAGE(0x1b16a0), IMAGE(0x1b7420),
     IMAGE(0x1bd1a0), IMAGE(0x1c2f20), IMAGE(0x1c8ca0), IMAGE(0x1cea20),
     IMAGE(0x1d47a0), IMAGE(0x1da520), IMAGE(0x1e02a0)}};
TEXTURE_SET(set_51, 2) = {INIT_NAMES_AND_LIST(set_51),
                          {IMAGE(0x2e85c0), IMAGE(0x2fe340)}};
REPEAT_SET_22(set_52);
REPEAT_SET_22(set_53);
REPEAT_SET_22(set_54);
REPEAT_SET_22(set_55);
REPEAT_SET_22(set_56);
REPEAT_SET_22(set_57);
TEXTURE_SET(set_58, 1) = {INIT_NAMES_AND_LIST(set_58), {IMAGE(0x3040c0)}};
REPEAT_SET_00(set_59);
REPEAT_SET_05(set_60);
REPEAT_SET_01(set_61);
REPEAT_SET_02(set_62);
REPEAT_SET_05(set_63);

TextureBinding demo_21_textures[] = {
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
    BIND(set_60), BIND(set_61), BIND(set_62), BIND(set_63), {0, 0}};
