/* DEMO28.AFS's texture lists */
#include "sets.h"

#define REPEAT_SET_01(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x0b3a80)}}
#define REPEAT_SET_02(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x0c9800)}}
#define REPEAT_SET_12(id)                                                      \
    TEXTURE_SET(id, 2) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x124e6c), IMAGE(0x125bec)}}
#define REPEAT_SET_15(id)                                                      \
    TEXTURE_SET(id, 3) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x1286ec), IMAGE(0x1287ec), IMAGE(0x12956c)}}
#define REPEAT_SET_17(id)                                                      \
    TEXTURE_SET(id, 2) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x1286ec), IMAGE(0x1287ec)}}
#define REPEAT_SET_20(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x12b2ec)}}
#define REPEAT_SET_24(id)                                                      \
    TEXTURE_SET(id, 3) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x12b2ec), IMAGE(0x12cdec), IMAGE(0x12db6c)}}
#define REPEAT_SET_27(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x1287ec)}}
#define REPEAT_SET_39(id)                                                      \
    TEXTURE_SET(id, 5) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x12b2ec), IMAGE(0x12f66c), IMAGE(0x12e8ec),  \
                           IMAGE(0x12c06c), IMAGE(0x12db6c)}}
#define REPEAT_SET_46(id)                                                      \
    TEXTURE_SET(id, 3) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x12b2ec), IMAGE(0x12f66c), IMAGE(0x12db6c)}}
#define REPEAT_SET_47(id)                                                      \
    TEXTURE_SET(id, 3) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x1303ec), IMAGE(0x12b2ec), IMAGE(0x12db6c)}}
#define REPEAT_SET_49(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x13116c)}}
#define REPEAT_SET_54(id)                                                      \
    TEXTURE_SET(id, 4) = {                                                     \
        INIT_NAMES_AND_LIST(id),                                               \
        {IMAGE(0x12b2ec), IMAGE(0x12e8ec), IMAGE(0x12cdec), IMAGE(0x12db6c)}}
#define REPEAT_SET_71(id)                                                      \
    TEXTURE_SET(id, 3) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x1286ec), IMAGE(0x1303ec), IMAGE(0x1287ec)}}
#define REPEAT_SET_73(id)                                                      \
    TEXTURE_SET(id, 2) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x1330ec), IMAGE(0x12956c)}}
#define REPEAT_SET_80(id)                                                      \
    TEXTURE_SET(id, 3) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x133e6c), IMAGE(0x135bec), IMAGE(0x13796c)}}
#define REPEAT_SET_87(id)                                                      \
    TEXTURE_SET(id, 4) = {                                                     \
        INIT_NAMES_AND_LIST(id),                                               \
        {IMAGE(0x1396ec), IMAGE(0x139a6c), IMAGE(0x13b7ec), IMAGE(0x13d56c)}}
#define REPEAT_SET_88(id)                                                      \
    TEXTURE_SET(id, 3) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x1396ec), IMAGE(0x139a6c), IMAGE(0x13d56c)}}
#define REPEAT_SET_95(id)                                                      \
    TEXTURE_SET(id, 4) = {                                                     \
        INIT_NAMES_AND_LIST(id),                                               \
        {IMAGE(0x14016c), IMAGE(0x140eec), IMAGE(0x141c6c), IMAGE(0x1429ec)}}
#define REPEAT_SET_99(id)                                                      \
    TEXTURE_SET(id, 4) = {                                                     \
        INIT_NAMES_AND_LIST(id),                                               \
        {IMAGE(0x147d6c), IMAGE(0x149aec), IMAGE(0x14a86c), IMAGE(0x14b5ec)}}
#define REPEAT_SET_112(id)                                                     \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x19180c)}}

TEXTURE_SET(set_00, 67) = {
    INIT_NAMES_AND_LIST(set_00),
    {IMAGE(0x000000), IMAGE(0x001d80), IMAGE(0x003b00), IMAGE(0x004880),
     IMAGE(0x006600), IMAGE(0x008380), IMAGE(0x00a100), IMAGE(0x00be80),
     IMAGE(0x00dc00), IMAGE(0x00f980), IMAGE(0x011700), IMAGE(0x013480),
     IMAGE(0x015200), IMAGE(0x01af80), IMAGE(0x020d00), IMAGE(0x021080),
     IMAGE(0x026e00), IMAGE(0x028b80), IMAGE(0x02a900), IMAGE(0x02c680),
     IMAGE(0x02e400), IMAGE(0x030180), IMAGE(0x031f00), IMAGE(0x033c80),
     IMAGE(0x035a00), IMAGE(0x037780), IMAGE(0x039500), IMAGE(0x03f280),
     IMAGE(0x040000), IMAGE(0x041d80), IMAGE(0x043b00), IMAGE(0x049880),
     IMAGE(0x04f600), IMAGE(0x055380), IMAGE(0x05b100), IMAGE(0x060e80),
     IMAGE(0x066c00), IMAGE(0x06c980), IMAGE(0x06e700), IMAGE(0x074480),
     IMAGE(0x074800), IMAGE(0x076580), IMAGE(0x078300), IMAGE(0x07e080),
     IMAGE(0x083e00), IMAGE(0x084b80), IMAGE(0x086900), IMAGE(0x087680),
     IMAGE(0x088400), IMAGE(0x08a180), IMAGE(0x08bf00), IMAGE(0x08dc80),
     IMAGE(0x08fa00), IMAGE(0x090780), IMAGE(0x091500), IMAGE(0x091880),
     IMAGE(0x092600), IMAGE(0x093380), IMAGE(0x095100), IMAGE(0x096e80),
     IMAGE(0x097c00), IMAGE(0x099980), IMAGE(0x09b700), IMAGE(0x09c480),
     IMAGE(0x0a2200), IMAGE(0x0a7f80), IMAGE(0x0add00)}};
REPEAT_SET_01(set_01);
REPEAT_SET_02(set_02);
REPEAT_SET_02(set_03);
REPEAT_SET_02(set_04);
TEXTURE_SET(set_05, 8) = {INIT_NAMES_AND_LIST(set_05),
                          {IMAGE(0x000000), IMAGE(0x001d80), IMAGE(0x0cf580),
                           IMAGE(0x08dc80), IMAGE(0x0d0300), IMAGE(0x0d2080),
                           IMAGE(0x0d2e00), IMAGE(0x0e8b80)}};
TEXTURE_SET(set_06, 66) = {
    INIT_NAMES_AND_LIST(set_06),
    {IMAGE(0x000000), IMAGE(0x001d80), IMAGE(0x0e9900), IMAGE(0x003b00),
     IMAGE(0x004880), IMAGE(0x006600), IMAGE(0x008380), IMAGE(0x0e9bcc),
     IMAGE(0x00be80), IMAGE(0x00dc00), IMAGE(0x00f980), IMAGE(0x011700),
     IMAGE(0x013480), IMAGE(0x015200), IMAGE(0x01af80), IMAGE(0x020d00),
     IMAGE(0x021080), IMAGE(0x026e00), IMAGE(0x028b80), IMAGE(0x02a900),
     IMAGE(0x02c680), IMAGE(0x030180), IMAGE(0x031f00), IMAGE(0x033c80),
     IMAGE(0x035a00), IMAGE(0x037780), IMAGE(0x039500), IMAGE(0x03f280),
     IMAGE(0x040000), IMAGE(0x043b00), IMAGE(0x049880), IMAGE(0x04f600),
     IMAGE(0x055380), IMAGE(0x05b100), IMAGE(0x060e80), IMAGE(0x0eb94c),
     IMAGE(0x066c00), IMAGE(0x06c980), IMAGE(0x06e700), IMAGE(0x074480),
     IMAGE(0x074800), IMAGE(0x076580), IMAGE(0x078300), IMAGE(0x07e080),
     IMAGE(0x083e00), IMAGE(0x084b80), IMAGE(0x0f16cc), IMAGE(0x086900),
     IMAGE(0x087680), IMAGE(0x088400), IMAGE(0x08a180), IMAGE(0x08bf00),
     IMAGE(0x08dc80), IMAGE(0x08fa00), IMAGE(0x090780), IMAGE(0x091500),
     IMAGE(0x091880), IMAGE(0x092600), IMAGE(0x093380), IMAGE(0x095100),
     IMAGE(0x096e80), IMAGE(0x097c00), IMAGE(0x0f419c), IMAGE(0x099980),
     IMAGE(0x09b700), IMAGE(0x0a2200)}};
REPEAT_SET_01(set_07);
REPEAT_SET_02(set_08);
REPEAT_SET_02(set_09);
REPEAT_SET_02(set_10);
TEXTURE_SET(set_11, 15) = {INIT_NAMES_AND_LIST(set_11),
                           {IMAGE(0x020d00), IMAGE(0x0fec6c), IMAGE(0x1009ec),
                            IMAGE(0x100d6c), IMAGE(0x0cf580), IMAGE(0x08dc80),
                            IMAGE(0x101aec), IMAGE(0x0d0300), IMAGE(0x0d2080),
                            IMAGE(0x10286c), IMAGE(0x0d2e00), IMAGE(0x1035ec),
                            IMAGE(0x11936c), IMAGE(0x11f0ec), IMAGE(0x0e8b80)}};
REPEAT_SET_12(set_12);
REPEAT_SET_12(set_13);
TEXTURE_SET(set_14, 2) = {INIT_NAMES_AND_LIST(set_14),
                          {IMAGE(0x124e6c), IMAGE(0x12796c)}};
REPEAT_SET_15(set_15);
REPEAT_SET_15(set_16);
REPEAT_SET_17(set_17);
REPEAT_SET_17(set_18);
TEXTURE_SET(set_19, 4) = {
    INIT_NAMES_AND_LIST(set_19),
    {IMAGE(0x12b2ec), IMAGE(0x12c06c), IMAGE(0x12cdec), IMAGE(0x12db6c)}};
REPEAT_SET_20(set_20);
REPEAT_SET_20(set_21);
REPEAT_SET_17(set_22);
REPEAT_SET_17(set_23);
REPEAT_SET_24(set_24);
REPEAT_SET_20(set_25);
REPEAT_SET_20(set_26);
REPEAT_SET_27(set_27);
TEXTURE_SET(set_28, 3) = {INIT_NAMES_AND_LIST(set_28),
                          {IMAGE(0x12b2ec), IMAGE(0x12e8ec), IMAGE(0x12db6c)}};
TEXTURE_SET(set_29, 5) = {INIT_NAMES_AND_LIST(set_29),
                          {IMAGE(0x12b2ec), IMAGE(0x12e8ec), IMAGE(0x12c06c),
                           IMAGE(0x12cdec), IMAGE(0x12db6c)}};
REPEAT_SET_20(set_30);
REPEAT_SET_20(set_31);
REPEAT_SET_27(set_32);
REPEAT_SET_17(set_33);
TEXTURE_SET(set_34, 2) = {INIT_NAMES_AND_LIST(set_34),
                          {IMAGE(0x1287ec), IMAGE(0x12956c)}};
TEXTURE_SET(set_35, 3) = {INIT_NAMES_AND_LIST(set_35),
                          {IMAGE(0x12b2ec), IMAGE(0x12c06c), IMAGE(0x12db6c)}};
REPEAT_SET_20(set_36);
REPEAT_SET_20(set_37);
REPEAT_SET_24(set_38);
REPEAT_SET_39(set_39);
REPEAT_SET_39(set_40);
REPEAT_SET_20(set_41);
REPEAT_SET_20(set_42);
REPEAT_SET_20(set_43);
REPEAT_SET_20(set_44);
REPEAT_SET_17(set_45);
REPEAT_SET_46(set_46);
REPEAT_SET_47(set_47);
REPEAT_SET_20(set_48);
REPEAT_SET_49(set_49);
REPEAT_SET_47(set_50);
TEXTURE_SET(set_51, 5) = {INIT_NAMES_AND_LIST(set_51),
                          {IMAGE(0x12b2ec), IMAGE(0x12f66c), IMAGE(0x12e8ec),
                           IMAGE(0x12cdec), IMAGE(0x12db6c)}};
TEXTURE_SET(set_52, 2) = {INIT_NAMES_AND_LIST(set_52),
                          {IMAGE(0x132eec), IMAGE(0x132fec)}};
REPEAT_SET_17(set_53);
REPEAT_SET_54(set_54);
REPEAT_SET_20(set_55);
REPEAT_SET_20(set_56);
REPEAT_SET_54(set_57);
REPEAT_SET_20(set_58);
REPEAT_SET_24(set_59);
REPEAT_SET_20(set_60);
REPEAT_SET_17(set_61);
REPEAT_SET_24(set_62);
REPEAT_SET_46(set_63);
REPEAT_SET_20(set_64);
REPEAT_SET_20(set_65);
REPEAT_SET_17(set_66);
TEXTURE_SET(set_67, 2) = {INIT_NAMES_AND_LIST(set_67),
                          {IMAGE(0x12b2ec), IMAGE(0x12db6c)}};
REPEAT_SET_20(set_68);
REPEAT_SET_46(set_69);
REPEAT_SET_20(set_70);
REPEAT_SET_71(set_71);
REPEAT_SET_71(set_72);
REPEAT_SET_73(set_73);
REPEAT_SET_71(set_74);
REPEAT_SET_71(set_75);
REPEAT_SET_73(set_76);
REPEAT_SET_49(set_77);
REPEAT_SET_71(set_78);
REPEAT_SET_71(set_79);
REPEAT_SET_80(set_80);
REPEAT_SET_80(set_81);
TEXTURE_SET(set_82, 2) = {INIT_NAMES_AND_LIST(set_82),
                          {IMAGE(0x133e6c), IMAGE(0x13796c)}};
REPEAT_SET_80(set_83);
REPEAT_SET_80(set_84);
TEXTURE_SET(set_85, 6) = {INIT_NAMES_AND_LIST(set_85),
                          {IMAGE(0x12b2ec), IMAGE(0x12f66c), IMAGE(0x12e8ec),
                           IMAGE(0x12c06c), IMAGE(0x12cdec), IMAGE(0x12db6c)}};
REPEAT_SET_80(set_86);
REPEAT_SET_87(set_87);
REPEAT_SET_88(set_88);
REPEAT_SET_87(set_89);
TEXTURE_SET(set_90, 1) = {INIT_NAMES_AND_LIST(set_90), {IMAGE(0x13f2ec)}};
REPEAT_SET_88(set_91);
REPEAT_SET_88(set_92);
TEXTURE_SET(set_93, 1) = {INIT_NAMES_AND_LIST(set_93), {IMAGE(0x13f3ec)}};
TEXTURE_SET(set_94, 7) = {INIT_NAMES_AND_LIST(set_94),
                          {IMAGE(0x14016c), IMAGE(0x140eec), IMAGE(0x141c6c),
                           IMAGE(0x1429ec), IMAGE(0x14376c), IMAGE(0x1444ec),
                           IMAGE(0x14526c)}};
REPEAT_SET_95(set_95);
REPEAT_SET_95(set_96);
REPEAT_SET_95(set_97);
TEXTURE_SET(set_98, 1) = {INIT_NAMES_AND_LIST(set_98), {IMAGE(0x146fec)}};
REPEAT_SET_99(set_99);
REPEAT_SET_99(set_100);
TEXTURE_SET(set_101, 5) = {INIT_NAMES_AND_LIST(set_101),
                           {IMAGE(0x147d6c), IMAGE(0x14d36c), IMAGE(0x149aec),
                            IMAGE(0x14a86c), IMAGE(0x149aec)}};
TEXTURE_SET(set_102, 9) = {INIT_NAMES_AND_LIST(set_102),
                           {IMAGE(0x14f0ec), IMAGE(0x12956c), IMAGE(0x13796c),
                            IMAGE(0x14b5ec), IMAGE(0x150e6c), IMAGE(0x151bec),
                            IMAGE(0x135bec), IMAGE(0x15296c), IMAGE(0x1546ec)}};
TEXTURE_SET(set_103, 13) = {INIT_NAMES_AND_LIST(set_103),
                            {IMAGE(0x15546c), IMAGE(0x1561ec), IMAGE(0x156f6c),
                             IMAGE(0x157cec), IMAGE(0x14f0ec), IMAGE(0x12956c),
                             IMAGE(0x13796c), IMAGE(0x14b5ec), IMAGE(0x150e6c),
                             IMAGE(0x151bec), IMAGE(0x135bec), IMAGE(0x15296c),
                             IMAGE(0x1546ec)}};
TEXTURE_SET(set_104, 24) = {
    INIT_NAMES_AND_LIST(set_104),
    {IMAGE(0x158a6c), IMAGE(0x15a7ec), IMAGE(0x15c56c), IMAGE(0x15e2ec),
     IMAGE(0x16006c), IMAGE(0x1444ec), IMAGE(0x161dec), IMAGE(0x162b6c),
     IMAGE(0x1638ec), IMAGE(0x16466c), IMAGE(0x1653ec), IMAGE(0x16616c),
     IMAGE(0x166eec), IMAGE(0x167c6c), IMAGE(0x1699ec), IMAGE(0x169d6c),
     IMAGE(0x16a0ec), IMAGE(0x16a46c), IMAGE(0x14f0ec), IMAGE(0x16b1ec),
     IMAGE(0x16cf6c), IMAGE(0x16ecec), IMAGE(0x170a6c), IMAGE(0x1717ec)}};
TEXTURE_SET(set_105, 17) = {INIT_NAMES_AND_LIST(set_105),
                            {IMAGE(0x161dec), IMAGE(0x162b6c), IMAGE(0x1638ec),
                             IMAGE(0x16466c), IMAGE(0x1653ec), IMAGE(0x17256c),
                             IMAGE(0x16616c), IMAGE(0x1732ec), IMAGE(0x166eec),
                             IMAGE(0x17406c), IMAGE(0x174dec), IMAGE(0x14f0ec),
                             IMAGE(0x16b1ec), IMAGE(0x16cf6c), IMAGE(0x175b6c),
                             IMAGE(0x1778ec), IMAGE(0x17966c)}};
TEXTURE_SET(set_106, 15) = {
    INIT_NAMES_AND_LIST(set_106),
    {IMAGE(0x161dec), IMAGE(0x162b6c), IMAGE(0x1638ec), IMAGE(0x16466c),
     IMAGE(0x1653ec), IMAGE(0x17256c), IMAGE(0x16616c), IMAGE(0x1732ec),
     IMAGE(0x166eec), IMAGE(0x17406c), IMAGE(0x14f0ec), IMAGE(0x16cf6c),
     IMAGE(0x16ecec), IMAGE(0x175b6c), IMAGE(0x170a6c)}};
TEXTURE_SET(set_107, 4) = {
    INIT_NAMES_AND_LIST(set_107),
    {IMAGE(0x1653ec), IMAGE(0x1732ec), IMAGE(0x16cf6c), IMAGE(0x17f3ec)}};
TEXTURE_SET(set_108, 7) = {INIT_NAMES_AND_LIST(set_108),
                           {IMAGE(0x1653ec), IMAGE(0x16616c), IMAGE(0x1732ec),
                            IMAGE(0x14f0ec), IMAGE(0x16cf6c), IMAGE(0x17f3ec),
                            IMAGE(0x18016c)}};
TEXTURE_SET(set_109, 5) = {INIT_NAMES_AND_LIST(set_109),
                           {IMAGE(0x14f0ec), IMAGE(0x180eec), IMAGE(0x181c6c),
                            IMAGE(0x1829ec), IMAGE(0x18320c)}};
TEXTURE_SET(set_110, 2) = {INIT_NAMES_AND_LIST(set_110),
                           {IMAGE(0x183f8c), IMAGE(0x189d0c)}};
TEXTURE_SET(set_111, 1) = {INIT_NAMES_AND_LIST(set_111), {IMAGE(0x18fa8c)}};
REPEAT_SET_112(set_112);
REPEAT_SET_112(set_113);
REPEAT_SET_112(set_114);
TEXTURE_SET(set_115, 3) = {INIT_NAMES_AND_LIST(set_115),
                           {IMAGE(0x19758c), IMAGE(0x19930c), IMAGE(0x19b08c)}};
TEXTURE_SET(set_116, 35) = {
    INIT_NAMES_AND_LIST(set_116),
    {IMAGE(0x19b158), IMAGE(0x1a0ed8), IMAGE(0x1a6c58), IMAGE(0x1ac9d8),
     IMAGE(0x1b2758), IMAGE(0x1b2ad8), IMAGE(0x1b3858), IMAGE(0x1b3bd8),
     IMAGE(0x1b3cd8), IMAGE(0x1b4058), IMAGE(0x1b9dd8), IMAGE(0x1bfb58),
     IMAGE(0x1bfed8), IMAGE(0x1c0c58), IMAGE(0x1c69d8), IMAGE(0x1cc758),
     IMAGE(0x1d24d8), IMAGE(0x1d8258), IMAGE(0x1ddfd8), IMAGE(0x1e3d58),
     IMAGE(0x1e9ad8), IMAGE(0x1ef858), IMAGE(0x1efbd8), IMAGE(0x1eff58),
     IMAGE(0x1f5cd8), IMAGE(0x1f6058), IMAGE(0x1fbdd8), IMAGE(0x201b58),
     IMAGE(0x2028d8), IMAGE(0x203658), IMAGE(0x2043d8), IMAGE(0x20a158),
     IMAGE(0x20fed8), IMAGE(0x215c58), IMAGE(0x2179d8)}};
TEXTURE_SET(set_117, 4) = {
    INIT_NAMES_AND_LIST(set_117),
    {IMAGE(0x21d758), IMAGE(0x21f4d8), IMAGE(0x221258), IMAGE(0x222fd8)}};
TEXTURE_SET(set_118, 2) = {INIT_NAMES_AND_LIST(set_118),
                           {IMAGE(0x224d58), IMAGE(0x225ad8)}};
TEXTURE_SET(set_119, 6) = {INIT_NAMES_AND_LIST(set_119),
                           {IMAGE(0x21d758), IMAGE(0x226858), IMAGE(0x22c5d8),
                            IMAGE(0x22e358), IMAGE(0x2340d8), IMAGE(0x2340d8)}};
TEXTURE_SET(set_120, 8) = {INIT_NAMES_AND_LIST(set_120),
                           {IMAGE(0x222fd8), IMAGE(0x239e58), IMAGE(0x23fbd8),
                            IMAGE(0x241958), IMAGE(0x2476d8), IMAGE(0x24d458),
                            IMAGE(0x24ec78), IMAGE(0x2509f8)}};
TEXTURE_SET(set_121, 4) = {
    INIT_NAMES_AND_LIST(set_121),
    {IMAGE(0x252778), IMAGE(0x2544f8), IMAGE(0x256278), IMAGE(0x257ff8)}};
TEXTURE_SET(set_122, 2) = {INIT_NAMES_AND_LIST(set_122),
                           {IMAGE(0x25dd78), IMAGE(0x263af8)}};
TEXTURE_SET(set_123, 1) = {INIT_NAMES_AND_LIST(set_123), {IMAGE(0x263bc8)}};
TEXTURE_SET(set_124, 2) = {INIT_NAMES_AND_LIST(set_124),
                           {IMAGE(0x269948), IMAGE(0x263af8)}};

TextureBinding demo_28_textures[] = {
    BIND(set_00),  BIND(set_01),  BIND(set_02),  BIND(set_03),  BIND(set_04),
    BIND(set_05),  BIND(set_06),  BIND(set_07),  BIND(set_08),  BIND(set_09),
    BIND(set_10),  BIND(set_11),  BIND(set_12),  BIND(set_13),  BIND(set_14),
    BIND(set_15),  BIND(set_16),  BIND(set_17),  BIND(set_18),  BIND(set_19),
    BIND(set_20),  BIND(set_21),  BIND(set_22),  BIND(set_23),  BIND(set_24),
    BIND(set_25),  BIND(set_26),  BIND(set_27),  BIND(set_28),  BIND(set_29),
    BIND(set_30),  BIND(set_31),  BIND(set_32),  BIND(set_33),  BIND(set_34),
    BIND(set_35),  BIND(set_36),  BIND(set_37),  BIND(set_38),  BIND(set_39),
    BIND(set_40),  BIND(set_41),  BIND(set_42),  BIND(set_43),  BIND(set_44),
    BIND(set_45),  BIND(set_46),  BIND(set_47),  BIND(set_48),  BIND(set_49),
    BIND(set_50),  BIND(set_51),  BIND(set_52),  BIND(set_53),  BIND(set_54),
    BIND(set_55),  BIND(set_56),  BIND(set_57),  BIND(set_58),  BIND(set_59),
    BIND(set_60),  BIND(set_61),  BIND(set_62),  BIND(set_63),  BIND(set_64),
    BIND(set_65),  BIND(set_66),  BIND(set_67),  BIND(set_68),  BIND(set_69),
    BIND(set_70),  BIND(set_71),  BIND(set_72),  BIND(set_73),  BIND(set_74),
    BIND(set_75),  BIND(set_76),  BIND(set_77),  BIND(set_78),  BIND(set_79),
    BIND(set_80),  BIND(set_81),  BIND(set_82),  BIND(set_83),  BIND(set_84),
    BIND(set_85),  BIND(set_86),  BIND(set_87),  BIND(set_88),  BIND(set_89),
    BIND(set_90),  BIND(set_91),  BIND(set_92),  BIND(set_93),  BIND(set_94),
    BIND(set_95),  BIND(set_96),  BIND(set_97),  BIND(set_98),  BIND(set_99),
    BIND(set_100), BIND(set_101), BIND(set_102), BIND(set_103), BIND(set_104),
    BIND(set_105), BIND(set_106), BIND(set_107), BIND(set_108), BIND(set_109),
    BIND(set_110), BIND(set_111), BIND(set_112), BIND(set_113), BIND(set_114),
    BIND(set_115), BIND(set_116), BIND(set_117), BIND(set_118), BIND(set_119),
    BIND(set_120), BIND(set_121), BIND(set_122), BIND(set_123), BIND(set_124),
    {0, 0}};
