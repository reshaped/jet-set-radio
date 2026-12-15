/* DEMO29.AFS's texture lists */
#include "sets.h"

#define REPEAT_SET_00(id)                                                      \
    TEXTURE_SET(id, 5) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x000000), IMAGE(0x004820), IMAGE(0x00a5a0),  \
                           IMAGE(0x00edc0), IMAGE(0x014b40)}}
#define REPEAT_SET_01(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x019360)}}
#define REPEAT_SET_02(id)                                                      \
    TEXTURE_SET(id, 8) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x000000), IMAGE(0x004820), IMAGE(0x019b80),  \
                           IMAGE(0x01f900), IMAGE(0x025680), IMAGE(0x0296a0),  \
                           IMAGE(0x02a420), IMAGE(0x02b1a0)}}
#define REPEAT_SET_04(id)                                                      \
    TEXTURE_SET(id, 4) = {                                                     \
        INIT_NAMES_AND_LIST(id),                                               \
        {IMAGE(0x01f900), IMAGE(0x030f20), IMAGE(0x031ca0), IMAGE(0x032a20)}}
#define REPEAT_SET_05(id)                                                      \
    TEXTURE_SET(id, 2) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x032da0), IMAGE(0x033b20)}}
#define REPEAT_SET_08(id)                                                      \
    TEXTURE_SET(id, 3) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x036620), IMAGE(0x036720), IMAGE(0x0374a0)}}
#define REPEAT_SET_10(id)                                                      \
    TEXTURE_SET(id, 2) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x036620), IMAGE(0x036720)}}
#define REPEAT_SET_13(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x039220)}}
#define REPEAT_SET_17(id)                                                      \
    TEXTURE_SET(id, 3) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x039220), IMAGE(0x03ad20), IMAGE(0x03baa0)}}
#define REPEAT_SET_20(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x036720)}}
#define REPEAT_SET_32(id)                                                      \
    TEXTURE_SET(id, 5) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x039220), IMAGE(0x03d5a0), IMAGE(0x03c820),  \
                           IMAGE(0x039fa0), IMAGE(0x03baa0)}}
#define REPEAT_SET_39(id)                                                      \
    TEXTURE_SET(id, 3) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x039220), IMAGE(0x03d5a0), IMAGE(0x03baa0)}}
#define REPEAT_SET_40(id)                                                      \
    TEXTURE_SET(id, 3) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x03e320), IMAGE(0x039220), IMAGE(0x03baa0)}}
#define REPEAT_SET_42(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x03f0a0)}}
#define REPEAT_SET_47(id)                                                      \
    TEXTURE_SET(id, 4) = {                                                     \
        INIT_NAMES_AND_LIST(id),                                               \
        {IMAGE(0x039220), IMAGE(0x03c820), IMAGE(0x03ad20), IMAGE(0x03baa0)}}
#define REPEAT_SET_64(id)                                                      \
    TEXTURE_SET(id, 3) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x036620), IMAGE(0x03e320), IMAGE(0x036720)}}
#define REPEAT_SET_66(id)                                                      \
    TEXTURE_SET(id, 2) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x041020), IMAGE(0x0374a0)}}
#define REPEAT_SET_73(id)                                                      \
    TEXTURE_SET(id, 3) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x041da0), IMAGE(0x043b20), IMAGE(0x0458a0)}}
#define REPEAT_SET_80(id)                                                      \
    TEXTURE_SET(id, 4) = {                                                     \
        INIT_NAMES_AND_LIST(id),                                               \
        {IMAGE(0x047620), IMAGE(0x0479a0), IMAGE(0x049720), IMAGE(0x04b4a0)}}
#define REPEAT_SET_81(id)                                                      \
    TEXTURE_SET(id, 3) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x047620), IMAGE(0x0479a0), IMAGE(0x04b4a0)}}
#define REPEAT_SET_88(id)                                                      \
    TEXTURE_SET(id, 4) = {                                                     \
        INIT_NAMES_AND_LIST(id),                                               \
        {IMAGE(0x04e0a0), IMAGE(0x04ee20), IMAGE(0x04fba0), IMAGE(0x050920)}}
#define REPEAT_SET_92(id)                                                      \
    TEXTURE_SET(id, 4) = {                                                     \
        INIT_NAMES_AND_LIST(id),                                               \
        {IMAGE(0x055ca0), IMAGE(0x057a20), IMAGE(0x0587a0), IMAGE(0x059520)}}
#define REPEAT_SET_105(id)                                                     \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x09f740)}}
#define REPEAT_SET_110(id)                                                     \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x16cf2c)}}
#define REPEAT_SET_115(id)                                                     \
    TEXTURE_SET(id, 2) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x1d21ac), IMAGE(0x1d2f2c)}}

REPEAT_SET_00(set_00);
REPEAT_SET_01(set_01);
REPEAT_SET_02(set_02);
REPEAT_SET_02(set_03);
REPEAT_SET_04(set_04);
REPEAT_SET_05(set_05);
REPEAT_SET_05(set_06);
TEXTURE_SET(set_07, 2) = {INIT_NAMES_AND_LIST(set_07),
                          {IMAGE(0x032da0), IMAGE(0x0358a0)}};
REPEAT_SET_08(set_08);
REPEAT_SET_08(set_09);
REPEAT_SET_10(set_10);
REPEAT_SET_10(set_11);
TEXTURE_SET(set_12, 4) = {
    INIT_NAMES_AND_LIST(set_12),
    {IMAGE(0x039220), IMAGE(0x039fa0), IMAGE(0x03ad20), IMAGE(0x03baa0)}};
REPEAT_SET_13(set_13);
REPEAT_SET_13(set_14);
REPEAT_SET_10(set_15);
REPEAT_SET_10(set_16);
REPEAT_SET_17(set_17);
REPEAT_SET_13(set_18);
REPEAT_SET_13(set_19);
REPEAT_SET_20(set_20);
TEXTURE_SET(set_21, 3) = {INIT_NAMES_AND_LIST(set_21),
                          {IMAGE(0x039220), IMAGE(0x03c820), IMAGE(0x03baa0)}};
TEXTURE_SET(set_22, 5) = {INIT_NAMES_AND_LIST(set_22),
                          {IMAGE(0x039220), IMAGE(0x03c820), IMAGE(0x039fa0),
                           IMAGE(0x03ad20), IMAGE(0x03baa0)}};
REPEAT_SET_13(set_23);
REPEAT_SET_13(set_24);
REPEAT_SET_20(set_25);
REPEAT_SET_10(set_26);
TEXTURE_SET(set_27, 2) = {INIT_NAMES_AND_LIST(set_27),
                          {IMAGE(0x036720), IMAGE(0x0374a0)}};
TEXTURE_SET(set_28, 3) = {INIT_NAMES_AND_LIST(set_28),
                          {IMAGE(0x039220), IMAGE(0x039fa0), IMAGE(0x03baa0)}};
REPEAT_SET_13(set_29);
REPEAT_SET_13(set_30);
REPEAT_SET_17(set_31);
REPEAT_SET_32(set_32);
REPEAT_SET_32(set_33);
REPEAT_SET_13(set_34);
REPEAT_SET_13(set_35);
REPEAT_SET_13(set_36);
REPEAT_SET_13(set_37);
REPEAT_SET_10(set_38);
REPEAT_SET_39(set_39);
REPEAT_SET_40(set_40);
REPEAT_SET_13(set_41);
REPEAT_SET_42(set_42);
REPEAT_SET_40(set_43);
TEXTURE_SET(set_44, 5) = {INIT_NAMES_AND_LIST(set_44),
                          {IMAGE(0x039220), IMAGE(0x03d5a0), IMAGE(0x03c820),
                           IMAGE(0x03ad20), IMAGE(0x03baa0)}};
TEXTURE_SET(set_45, 2) = {INIT_NAMES_AND_LIST(set_45),
                          {IMAGE(0x040e20), IMAGE(0x040f20)}};
REPEAT_SET_10(set_46);
REPEAT_SET_47(set_47);
REPEAT_SET_13(set_48);
REPEAT_SET_13(set_49);
REPEAT_SET_47(set_50);
REPEAT_SET_13(set_51);
REPEAT_SET_17(set_52);
REPEAT_SET_13(set_53);
REPEAT_SET_10(set_54);
REPEAT_SET_17(set_55);
REPEAT_SET_39(set_56);
REPEAT_SET_13(set_57);
REPEAT_SET_13(set_58);
REPEAT_SET_10(set_59);
TEXTURE_SET(set_60, 2) = {INIT_NAMES_AND_LIST(set_60),
                          {IMAGE(0x039220), IMAGE(0x03baa0)}};
REPEAT_SET_13(set_61);
REPEAT_SET_39(set_62);
REPEAT_SET_13(set_63);
REPEAT_SET_64(set_64);
REPEAT_SET_64(set_65);
REPEAT_SET_66(set_66);
REPEAT_SET_64(set_67);
REPEAT_SET_64(set_68);
REPEAT_SET_66(set_69);
REPEAT_SET_42(set_70);
REPEAT_SET_64(set_71);
REPEAT_SET_64(set_72);
REPEAT_SET_73(set_73);
REPEAT_SET_73(set_74);
TEXTURE_SET(set_75, 2) = {INIT_NAMES_AND_LIST(set_75),
                          {IMAGE(0x041da0), IMAGE(0x0458a0)}};
REPEAT_SET_73(set_76);
REPEAT_SET_73(set_77);
TEXTURE_SET(set_78, 6) = {INIT_NAMES_AND_LIST(set_78),
                          {IMAGE(0x039220), IMAGE(0x03d5a0), IMAGE(0x03c820),
                           IMAGE(0x039fa0), IMAGE(0x03ad20), IMAGE(0x03baa0)}};
REPEAT_SET_73(set_79);
REPEAT_SET_80(set_80);
REPEAT_SET_81(set_81);
REPEAT_SET_80(set_82);
TEXTURE_SET(set_83, 1) = {INIT_NAMES_AND_LIST(set_83), {IMAGE(0x04d220)}};
REPEAT_SET_81(set_84);
REPEAT_SET_81(set_85);
TEXTURE_SET(set_86, 1) = {INIT_NAMES_AND_LIST(set_86), {IMAGE(0x04d320)}};
TEXTURE_SET(set_87, 7) = {INIT_NAMES_AND_LIST(set_87),
                          {IMAGE(0x04e0a0), IMAGE(0x04ee20), IMAGE(0x04fba0),
                           IMAGE(0x050920), IMAGE(0x0516a0), IMAGE(0x052420),
                           IMAGE(0x0531a0)}};
REPEAT_SET_88(set_88);
REPEAT_SET_88(set_89);
REPEAT_SET_88(set_90);
TEXTURE_SET(set_91, 1) = {INIT_NAMES_AND_LIST(set_91), {IMAGE(0x054f20)}};
REPEAT_SET_92(set_92);
REPEAT_SET_92(set_93);
TEXTURE_SET(set_94, 5) = {INIT_NAMES_AND_LIST(set_94),
                          {IMAGE(0x055ca0), IMAGE(0x05b2a0), IMAGE(0x057a20),
                           IMAGE(0x0587a0), IMAGE(0x057a20)}};
TEXTURE_SET(set_95, 9) = {INIT_NAMES_AND_LIST(set_95),
                          {IMAGE(0x05d020), IMAGE(0x0374a0), IMAGE(0x0458a0),
                           IMAGE(0x059520), IMAGE(0x05eda0), IMAGE(0x05fb20),
                           IMAGE(0x043b20), IMAGE(0x0608a0), IMAGE(0x062620)}};
TEXTURE_SET(set_96, 13) = {INIT_NAMES_AND_LIST(set_96),
                           {IMAGE(0x0633a0), IMAGE(0x064120), IMAGE(0x064ea0),
                            IMAGE(0x065c20), IMAGE(0x05d020), IMAGE(0x0374a0),
                            IMAGE(0x0458a0), IMAGE(0x059520), IMAGE(0x05eda0),
                            IMAGE(0x05fb20), IMAGE(0x043b20), IMAGE(0x0608a0),
                            IMAGE(0x062620)}};
TEXTURE_SET(set_97, 24) = {
    INIT_NAMES_AND_LIST(set_97),
    {IMAGE(0x0669a0), IMAGE(0x068720), IMAGE(0x06a4a0), IMAGE(0x06c220),
     IMAGE(0x06dfa0), IMAGE(0x052420), IMAGE(0x06fd20), IMAGE(0x070aa0),
     IMAGE(0x071820), IMAGE(0x0725a0), IMAGE(0x073320), IMAGE(0x0740a0),
     IMAGE(0x074e20), IMAGE(0x075ba0), IMAGE(0x077920), IMAGE(0x077ca0),
     IMAGE(0x078020), IMAGE(0x0783a0), IMAGE(0x05d020), IMAGE(0x079120),
     IMAGE(0x07aea0), IMAGE(0x07cc20), IMAGE(0x07e9a0), IMAGE(0x07f720)}};
TEXTURE_SET(set_98, 17) = {INIT_NAMES_AND_LIST(set_98),
                           {IMAGE(0x06fd20), IMAGE(0x070aa0), IMAGE(0x071820),
                            IMAGE(0x0725a0), IMAGE(0x073320), IMAGE(0x0804a0),
                            IMAGE(0x0740a0), IMAGE(0x081220), IMAGE(0x074e20),
                            IMAGE(0x081fa0), IMAGE(0x082d20), IMAGE(0x05d020),
                            IMAGE(0x079120), IMAGE(0x07aea0), IMAGE(0x083aa0),
                            IMAGE(0x085820), IMAGE(0x0875a0)}};
TEXTURE_SET(set_99, 15) = {INIT_NAMES_AND_LIST(set_99),
                           {IMAGE(0x06fd20), IMAGE(0x070aa0), IMAGE(0x071820),
                            IMAGE(0x0725a0), IMAGE(0x073320), IMAGE(0x0804a0),
                            IMAGE(0x0740a0), IMAGE(0x081220), IMAGE(0x074e20),
                            IMAGE(0x081fa0), IMAGE(0x05d020), IMAGE(0x07aea0),
                            IMAGE(0x07cc20), IMAGE(0x083aa0), IMAGE(0x07e9a0)}};
TEXTURE_SET(set_100, 4) = {
    INIT_NAMES_AND_LIST(set_100),
    {IMAGE(0x073320), IMAGE(0x081220), IMAGE(0x07aea0), IMAGE(0x08d320)}};
TEXTURE_SET(set_101, 7) = {INIT_NAMES_AND_LIST(set_101),
                           {IMAGE(0x073320), IMAGE(0x0740a0), IMAGE(0x081220),
                            IMAGE(0x05d020), IMAGE(0x07aea0), IMAGE(0x08d320),
                            IMAGE(0x08e0a0)}};
TEXTURE_SET(set_102, 5) = {INIT_NAMES_AND_LIST(set_102),
                           {IMAGE(0x05d020), IMAGE(0x08ee20), IMAGE(0x08fba0),
                            IMAGE(0x090920), IMAGE(0x091140)}};
TEXTURE_SET(set_103, 2) = {INIT_NAMES_AND_LIST(set_103),
                           {IMAGE(0x091ec0), IMAGE(0x097c40)}};
TEXTURE_SET(set_104, 1) = {INIT_NAMES_AND_LIST(set_104), {IMAGE(0x09d9c0)}};
REPEAT_SET_105(set_105);
REPEAT_SET_105(set_106);
REPEAT_SET_105(set_107);
TEXTURE_SET(set_108, 66) = {
    INIT_NAMES_AND_LIST(set_108),
    {IMAGE(0x0a54c0), IMAGE(0x0a7240), IMAGE(0x0a8fc0), IMAGE(0x0a928c),
     IMAGE(0x0aa00c), IMAGE(0x0abd8c), IMAGE(0x0adb0c), IMAGE(0x0af88c),
     IMAGE(0x0b160c), IMAGE(0x0b338c), IMAGE(0x0b510c), IMAGE(0x0b6e8c),
     IMAGE(0x0b8c0c), IMAGE(0x0ba98c), IMAGE(0x0c070c), IMAGE(0x0c648c),
     IMAGE(0x0c680c), IMAGE(0x0cc58c), IMAGE(0x0ce30c), IMAGE(0x0d008c),
     IMAGE(0x0d1e0c), IMAGE(0x0d3b8c), IMAGE(0x0d590c), IMAGE(0x0d768c),
     IMAGE(0x0d940c), IMAGE(0x0db18c), IMAGE(0x0dcf0c), IMAGE(0x0e2c8c),
     IMAGE(0x0e3a0c), IMAGE(0x0e578c), IMAGE(0x0eb50c), IMAGE(0x0f128c),
     IMAGE(0x0f700c), IMAGE(0x0fcd8c), IMAGE(0x102b0c), IMAGE(0x10888c),
     IMAGE(0x10e60c), IMAGE(0x11438c), IMAGE(0x11610c), IMAGE(0x11be8c),
     IMAGE(0x11c20c), IMAGE(0x11df8c), IMAGE(0x11fd0c), IMAGE(0x125a8c),
     IMAGE(0x12b80c), IMAGE(0x12c58c), IMAGE(0x12e30c), IMAGE(0x130ddc),
     IMAGE(0x131b5c), IMAGE(0x1328dc), IMAGE(0x13465c), IMAGE(0x1363dc),
     IMAGE(0x13815c), IMAGE(0x139edc), IMAGE(0x13ac5c), IMAGE(0x13b9dc),
     IMAGE(0x13bd5c), IMAGE(0x13cadc), IMAGE(0x13d85c), IMAGE(0x13f5dc),
     IMAGE(0x14135c), IMAGE(0x1420dc), IMAGE(0x143e5c), IMAGE(0x14e92c),
     IMAGE(0x1506ac), IMAGE(0x15142c)}};
TEXTURE_SET(set_109, 1) = {INIT_NAMES_AND_LIST(set_109), {IMAGE(0x1571ac)}};
REPEAT_SET_110(set_110);
REPEAT_SET_110(set_111);
REPEAT_SET_110(set_112);
TEXTURE_SET(set_113, 15) = {
    INIT_NAMES_AND_LIST(set_113),
    {IMAGE(0x0c648c), IMAGE(0x172cac), IMAGE(0x174a2c), IMAGE(0x174dac),
     IMAGE(0x175b2c), IMAGE(0x13815c), IMAGE(0x1768ac), IMAGE(0x17762c),
     IMAGE(0x1793ac), IMAGE(0x17a12c), IMAGE(0x17aeac), IMAGE(0x190c2c),
     IMAGE(0x1a69ac), IMAGE(0x1ac72c), IMAGE(0x1b24ac)}};
TEXTURE_SET(set_114, 9) = {INIT_NAMES_AND_LIST(set_114),
                           {IMAGE(0x1b322c), IMAGE(0x1b8fac), IMAGE(0x1bed2c),
                            IMAGE(0x1c4aac), IMAGE(0x1c682c), IMAGE(0x1cc5ac),
                            IMAGE(0x1cc92c), IMAGE(0x1ce6ac), IMAGE(0x1d042c)}};
REPEAT_SET_115(set_115);
REPEAT_SET_115(set_116);
TEXTURE_SET(set_117, 1) = {INIT_NAMES_AND_LIST(set_117), {IMAGE(0x1d302c)}};
TEXTURE_SET(set_118, 1) = {INIT_NAMES_AND_LIST(set_118), {IMAGE(0x1d8dac)}};
TEXTURE_SET(set_119, 2) = {INIT_NAMES_AND_LIST(set_119),
                           {IMAGE(0x1deb2c), IMAGE(0x1e48ac)}};
REPEAT_SET_00(set_120);
REPEAT_SET_01(set_121);
REPEAT_SET_02(set_122);
REPEAT_SET_04(set_123);

TextureBinding demo_29_textures[] = {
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
    BIND(set_120), BIND(set_121), BIND(set_122), BIND(set_123), {0, 0}};
