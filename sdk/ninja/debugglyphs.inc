/* 16x16 character grid in PowerVR order. each GLYPH is one 8x8 cell */
    /* 0x00 */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0x10 */
    GLYPH(TW_TW, ST_WS, TT_TT, TT_TT,
          TW_TW, WW_WW, ST_WS, TT_TT,
          TW_TW, WW_WS, SS_ST, TT_TT,
          TW_TS, SS_ST, TT_TT, TT_TT),
    /* 0x01 */
    GLYPH(TT_TW, WW_SS, WS_SW, TT_ST,
          WS_WS, WS_SS, WS_SS, WS_WS,
          WS_TW, WS_SW, WS_SW, WS_SS,
          TT_TT, WW_SS, WS_SS, ST_TT),
    /* 0x11 */
    GLYPH(TT_TT, TW_WW, ST_ST, TT_TT,
          TW_WW, WW_WW, ST_ST, TT_TT,
          SW_TS, WW_WW, ST_ST, TT_TT,
          TT_TT, SW_TS, ST_ST, TT_TT),
    /* 0x20 space */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0x30 0 */
    GLYPH(TT_WW, WW_SS, WW_SW, ST_WS,
          WW_WW, WS_SW, TW_SW, WS_WS,
          WW_WW, SS_ST, WW_SW, WS_WS,
          SS_TT, WW_SS, WW_SS, SS_ST),
    /* 0x21 ! */
    GLYPH(TT_TT, TW_TW, WS_WS, TT_TT,
          TT_TT, TW_TW, WS_WS, TT_TT,
          TT_TT, TS_TW, SS_WS, TT_TT,
          TT_TT, TW_TS, WS_SS, TT_TT),
    /* 0x31 1 */
    GLYPH(TT_TT, TW_WW, WS_WS, TT_TT,
          TT_TT, SW_TW, WS_WS, TT_TT,
          TT_TT, TW_TW, WS_WS, TT_TT,
          TT_TT, TW_TS, WS_SS, TT_TT),
    /* 0x02 */
    GLYPH(WW_WS, ST_WW, TW_WS, WS_WS,
          SW_TW, SW_WW, SW_WW, SS_ST,
          TW_WS, SW_WS, SW_WS, ST_WS,
          WW_SS, ST_ST, SW_TS, WS_SS),
    /* 0x12 */
    GLYPH(TT_TT, TW_WW, ST_WS, TT_TT,
          TW_TS, WW_SW, WW_SS, ST_ST,
          TW_TS, WW_WW, WW_WS, ST_ST,
          TT_TT, SW_TS, SS_ST, TT_TT),
    /* 0x03 */
    GLYPH(TT_TW, TT_ST, TT_TW, TT_ST,
          WW_WW, WS_WW, WW_WW, WS_WS,
          SW_TS, WW_WW, WW_WS, SS_ST,
          TT_TT, SW_TS, SS_ST, TT_TT),
    /* 0x13 */
    GLYPH(TW_WW, ST_WS, TW_WW, ST_WS,
          WW_WW, WS_WS, WW_WW, WS_WS,
          SW_TS, SS_ST, SW_TS, SS_ST,
          TW_TS, ST_ST, TW_TS, ST_ST),
    /* 0x22 " */
    GLYPH(TT_TW, WS_SW, WS_SS, TT_TT,
          TS_TT, SS_TT, ST_TT, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0x32 2 */
    GLYPH(TW_WW, WW_SS, WW_SW, ST_WS,
          SS_TT, ST_TW, TW_WW, WS_ST,
          TW_WW, WW_SS, SS_ST, ST_TT,
          WW_SS, WW_SS, WW_SS, WS_SS),
    /* 0x23 # */
    GLYPH(TT_TW, TT_ST, WS_WW, TT_ST,
          TW_WW, WW_SS, WS_WW, ST_ST,
          SW_WW, WW_SS, WS_WS, ST_TT,
          SW_TS, ST_ST, SS_TT, TT_TT),
    /* 0x33 3 */
    GLYPH(TW_WW, WW_SS, WW_SW, ST_WS,
          SS_TT, ST_TW, TW_WW, WS_SS,
          TT_WW, TS_ST, SW_TW, WS_WS,
          SW_TS, WW_SS, WW_SS, SS_ST),
    /* 0x40 @ */
    GLYPH(TW_WS, WW_WW, WW_SS, ST_WS,
          WS_WS, SS_WW, WS_WS, WS_WS,
          WS_WS, WS_SW, WS_WS, WS_WS,
          SW_TS, WW_SS, WW_SS, ST_ST),
    /* 0x50 P */
    GLYPH(WW_WW, WW_SS, WW_SW, ST_WS,
          WW_WW, ST_WW, TW_WW, WS_SS,
          WW_WW, SS_ST, SS_TT, ST_TT,
          WW_SS, ST_ST, TT_TT, TT_TT),
    /* 0x41 A */
    GLYPH(TT_TW, WW_WS, WS_WW, TT_ST,
          WW_WW, ST_ST, TW_TW, WS_WS,
          WW_WW, WW_SS, WW_SW, WS_WS,
          WW_SS, ST_ST, TW_TS, WS_SS),
    /* 0x51 Q */
    GLYPH(TT_TW, WW_WS, WW_SW, ST_WS,
          WW_WW, SS_ST, TW_TW, WS_WS,
          WW_WW, SW_SW, SW_WW, WS_SS,
          SW_TS, WW_SS, SW_TS, WS_SS),
    /* 0x60 ` */
    GLYPH(TT_TT, TW_TS, ST_WS, TT_TT,
          TT_TT, TT_TT, SS_TT, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0x70 p */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          WW_WW, WW_SW, ST_WS, TT_TT,
          WW_WW, SW_WW, WS_SS, TT_TT,
          WW_SS, SS_ST, ST_TT, TT_TT),
    /* 0x61 a */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          WW_SS, WW_SW, ST_WS, TT_TT,
          TW_WW, WW_SW, WS_WS, TT_TT,
          WW_SS, WW_SS, WS_SS, TT_TT),
    /* 0x71 q */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TW_WW, WW_SW, ST_WS, TT_TT,
          WW_SW, SW_WW, WS_WS, TT_TT,
          TS_TT, SW_TS, WS_SS, TT_TT),
    /* 0x42 B */
    GLYPH(WW_WW, WW_SS, WW_SW, ST_WS,
          WW_WW, ST_WW, TW_WW, WS_SS,
          WW_WW, SS_ST, SW_TW, WS_WS,
          WW_SS, WW_SS, WW_SS, SS_ST),
    /* 0x52 R */
    GLYPH(WW_WW, WW_SS, WW_SW, TT_WS,
          WW_WW, ST_WW, TW_WW, WS_SS,
          WW_WW, SS_ST, WW_SW, ST_WT,
          WW_SS, ST_ST, TW_TS, WS_SS),
    /* 0x43 C */
    GLYPH(TW_WW, WW_SS, WW_SW, ST_WS,
          WW_WW, ST_ST, SS_TT, SS_TT,
          WW_WW, ST_ST, TT_TW, TT_WS,
          SW_SS, WW_SS, WW_SS, SS_ST),
    /* 0x53 S */
    GLYPH(TW_WW, WW_SS, WW_SW, ST_WS,
          WW_SW, WW_WW, SS_WW, SS_ST,
          TS_WS, SW_TS, WW_SW, WS_WS,
          WW_SS, WW_SS, WW_SS, SS_ST),
    /* 0x62 b */
    GLYPH(TT_WW, TT_ST, TT_TT, TT_TT,
          WW_WW, ST_WW, TT_ST, TT_TT,
          WW_WW, SW_SW, WS_WS, TT_TT,
          WW_SS, WW_SS, WS_SS, TT_TT),
    /* 0x72 r */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          WW_WW, SW_WW, WS_SS, TT_TT,
          WW_WW, SS_ST, ST_TT, TT_TT,
          WW_SS, ST_ST, TT_TT, TT_TT),
    /* 0x63 c */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TW_WW, WW_SW, ST_WS, TT_TT,
          WW_WW, SS_SW, SS_WS, TT_TT,
          SW_TS, WW_SS, SS_ST, TT_TT),
    /* 0x73 s */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TW_WW, WW_SS, WS_SS, TT_TT,
          WW_SS, WW_SW, WS_WS, TT_TT,
          WW_SS, WW_SS, SS_ST, TT_TT),
    /* 0x04 */
    GLYPH(TT_TT, TW_WW, ST_WS, TT_TT,
          TW_WW, WW_WW, WW_WW, ST_WS,
          SW_TS, WW_WW, WW_WS, SS_ST,
          TT_TT, SW_TS, SS_ST, TT_TT),
    /* 0x14 */
    GLYPH(TT_TW, TT_WW, TT_WW, TT_ST,
          WW_SW, WW_WW, SW_SW, ST_ST,
          TS_TT, SW_TW, SW_SW, ST_ST,
          TT_TT, TW_TS, SW_SS, ST_ST),
    /* 0x05 */
    GLYPH(TT_TT, TW_WW, ST_WS, TT_TT,
          TT_TW, WW_SW, WS_SW, TT_ST,
          WW_SW, WW_SW, WW_SW, WS_SS,
          TS_TT, SW_TS, SS_ST, ST_TT),
    /* 0x15 */
    GLYPH(TT_TT, TW_WW, WS_SS, TT_TT,
          TT_TT, WS_SW, WS_SS, TT_TT,
          TT_TT, WS_SW, WS_SS, TT_TT,
          TT_TT, WW_SS, ST_ST, TT_TT),
    /* 0x24 $ */
    GLYPH(TT_TW, TW_WW, ST_WW, TT_ST,
          WW_SW, SW_WW, SW_SS, WS_SS,
          TT_WW, TW_SW, WW_SW, ST_WS,
          SW_TS, WW_SS, WW_SS, SS_TT),
    /* 0x34 4 */
    GLYPH(TT_TT, TT_TW, WW_WW, ST_ST,
          TT_TW, WS_SS, WW_WW, ST_ST,
          WS_WW, ST_WW, WW_WW, ST_WS,
          SS_TT, SS_TT, WW_SS, SS_ST),
    /* 0x25 % */
    GLYPH(TT_TW, TT_WS, TT_TW, WS_WS,
          WS_WW, WS_SW, WW_WS, SS_ST,
          SS_TW, WW_WS, SW_WS, WS_WS,
          WW_SS, SS_ST, WW_SS, ST_ST),
    /* 0x35 5 */
    GLYPH(WW_WW, WW_SS, WW_SS, WS_SS,
          WW_WW, WW_SS, WW_SW, TT_WS,
          SS_WW, ST_ST, TW_TW, WS_WS,
          SW_TS, WW_SS, WW_SS, SS_ST),
    /* 0x06 */
    GLYPH(TT_TT, TW_WW, ST_WS, TT_TT,
          TW_WW, WW_WW, WW_WW, ST_WS,
          WW_WW, WW_SW, WW_SW, WS_WS,
          SS_TT, SW_TS, SS_ST, SS_TT),
    /* 0x16 */
    GLYPH(TT_TW, TT_WW, TT_WW, TT_ST,
          TW_TW, WW_WW, WW_WW, ST_ST,
          TW_TW, WW_WW, WW_WW, ST_ST,
          TS_TT, SS_TT, SS_TT, ST_TT),
    /* 0x07 */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TW, TT_ST, TT_TT,
          TT_TT, TS_TT, ST_TT, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0x17 */
    GLYPH(TT_TT, TW_WW, ST_WS, TT_TT,
          TT_TT, SW_TW, SS_ST, TT_TT,
          TT_TT, WW_SW, WS_SS, TT_TT,
          TW_TS, WW_SS, WW_SS, ST_ST),
    /* 0x26 & */
    GLYPH(TW_WW, WW_SW, WS_WS, TT_TT,
          SW_TW, WW_WW, SS_SW, TT_ST,
          WW_WS, SW_TT, WW_WW, ST_ST,
          WW_SS, WW_SS, SW_SS, WS_SS),
    /* 0x36 6 */
    GLYPH(TW_WW, WW_SS, WW_SW, ST_WS,
          WW_WW, ST_WW, TS_WW, SS_ST,
          WW_WW, SS_ST, SW_TW, WS_WS,
          SW_TS, WW_SS, WW_SS, SS_ST),
    /* 0x27 ' */
    GLYPH(TT_TT, TT_TW, WS_SS, TT_TT,
          TT_TT, TS_TT, ST_TT, TT_TT,
          TT_TT, TT_TT, TT_TW, TT_ST,
          TT_TT, TT_TT, TS_TT, ST_TT),
    /* 0x37 7 */
    GLYPH(WW_WW, WW_SS, WW_SW, WS_WS,
          SS_TT, ST_TT, TW_WW, WS_SS,
          TT_TT, TW_WW, WS_SS, ST_TT,
          TW_TS, WS_SS, ST_TT, TT_TT),
    /* 0x44 D */
    GLYPH(WW_WW, WW_SS, WS_WW, TT_ST,
          WW_WW, ST_ST, SW_TW, WS_WS,
          WW_WW, ST_ST, TW_WW, WS_SS,
          WW_SS, WW_SS, WS_SS, ST_TT),
    /* 0x54 T */
    GLYPH(WW_SS, WW_WW, WW_SS, WS_SS,
          TT_TT, WW_WW, ST_ST, TT_TT,
          TT_TT, WW_WW, ST_ST, TT_TT,
          TT_TT, WW_SS, ST_ST, TT_TT),
    /* 0x45 E */
    GLYPH(WW_WW, WW_SS, WW_SS, WS_SS,
          WW_WW, ST_WW, TT_WW, TT_ST,
          WW_WW, SS_ST, SS_TT, ST_TT,
          WW_SS, WW_SS, WW_SS, WS_SS),
    /* 0x55 U */
    GLYPH(WW_WW, ST_ST, TW_TW, WS_WS,
          WW_WW, ST_ST, TW_TW, WS_WS,
          WW_WW, ST_ST, TW_TW, WS_WS,
          SW_TS, WW_SS, WW_SS, SS_ST),
    /* 0x64 d */
    GLYPH(TT_TT, TT_TW, TT_WS, TT_TT,
          TT_TW, TW_WW, WS_WS, TT_TT,
          WW_WW, SW_SW, WS_WS, TT_TT,
          WW_SS, WW_SS, WS_SS, TT_TT),
    /* 0x74 t */
    GLYPH(TT_TW, TT_WS, TT_TT, TT_TT,
          TW_WW, WS_WW, TT_ST, TT_TT,
          SW_TW, WS_WS, ST_TT, TT_TT,
          TW_TS, WW_SS, ST_ST, TT_TT),
    /* 0x65 e */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TW_WW, WW_SS, ST_WS, TT_TT,
          WW_WW, WW_SS, WS_SS, TT_TT,
          SW_TS, WW_SS, WS_SS, TT_TT),
    /* 0x75 u */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          WW_WW, SW_SW, WS_WS, TT_TT,
          WW_WW, SW_SW, WS_WS, TT_TT,
          SW_TS, WW_SS, WS_SS, TT_TT),
    /* 0x46 F */
    GLYPH(WW_WW, WW_SS, WW_SS, WS_SS,
          WW_WW, ST_WW, TT_WW, TT_ST,
          WW_WW, SS_ST, SS_TT, ST_TT,
          WW_SS, ST_ST, TT_TT, TT_TT),
    /* 0x56 V */
    GLYPH(WW_WW, ST_ST, TW_TW, WS_WS,
          WW_WW, ST_WS, TW_WW, WS_WS,
          SW_TS, WW_WW, WW_WS, SS_ST,
          TT_TT, SW_TS, SS_ST, TT_TT),
    /* 0x47 G */
    GLYPH(TW_WW, WW_SS, WW_SW, ST_WS,
          WW_WW, ST_ST, TS_WW, SS_WS,
          WW_WW, ST_ST, SW_TW, WS_WS,
          SW_TS, WW_SS, WW_SS, SS_ST),
    /* 0x57 W */
    GLYPH(WW_WW, ST_ST, TW_TW, WS_WS,
          WW_WW, SW_SW, SW_SW, WS_WS,
          WW_WW, WW_WS, WW_WW, WS_WS,
          SW_TS, SS_ST, SW_TS, SS_ST),
    /* 0x66 f */
    GLYPH(TT_TT, TT_WW, TT_ST, TT_TT,
          TW_WW, WS_WW, ST_ST, TT_TT,
          SW_TW, WS_WS, ST_TT, TT_TT,
          TW_TS, WS_SS, TT_TT, TT_TT),
    /* 0x76 v */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          WW_WW, SW_SW, WS_WS, TT_TT,
          WW_SW, SW_WW, WS_SS, TT_TT,
          TS_TT, WS_SS, ST_TT, TT_TT),
    /* 0x67 g */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TW_WW, WW_SW, WS_WS, TT_TT,
          WW_SS, WW_SW, WS_WS, TT_TT,
          WW_SS, WW_SS, SS_ST, TT_TT),
    /* 0x77 w */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          WW_WW, SW_SW, WS_WS, WS_WS,
          WW_WW, SW_WW, WS_WW, WS_WS,
          SW_TS, WS_ST, WW_SS, SS_ST),
    /* 0x80 */
    GLYPH(TW_WS, WW_SS, WS_WW, TT_ST,
          WS_WS, TT_TT, SS_WW, ST_ST,
          SW_TS, WW_SW, WS_SS, ST_TT,
          TT_TT, WW_SS, ST_ST, TT_TT),
    /* 0x90 */
    GLYPH(TT_TT, TT_TW, WS_SS, TT_TT,
          WW_WW, WW_SS, WW_SS, ST_ST,
          WW_WW, WW_SS, WS_SS, TT_TT,
          WW_SS, WW_SS, WW_SS, ST_ST),
    /* 0x81 */
    GLYPH(WW_SS, SW_SS, WS_SS, TT_TT,
          WW_WW, SW_SW, WS_WS, TT_TT,
          WW_WW, SW_SW, WS_WS, TT_TT,
          SW_TS, WW_SS, WS_SS, TT_TT),
    /* 0x91 */
    GLYPH(TT_TW, TT_WS, TT_WW, TT_ST,
          WS_SS, SW_TW, SS_WW, WS_WS,
          WW_WS, WW_SW, SS_WS, SS_WS,
          SW_TS, WS_SS, SW_TS, SS_ST),
    /* 0xa0 */
    GLYPH(TT_TW, WS_SS, TT_TT, TT_TT,
          WW_SS, WW_SW, ST_WS, TT_TT,
          TW_WW, WW_SW, WS_WS, TT_TT,
          WW_SS, WW_SS, WS_SS, TT_TT),
    /* 0xb0 */
    GLYPH(WS_SS, TW_TS, ST_ST, WS_SS,
          TT_WS, TT_TW, TT_ST, TT_WS,
          SS_TT, TS_TT, ST_TT, SS_TT,
          WS_SS, TW_TS, ST_ST, WS_SS),
    /* 0xa1 */
    GLYPH(TT_TT, TT_TT, TT_WS, TT_TT,
          TT_TT, TW_TS, SS_ST, TT_TT,
          TT_TT, WW_WW, ST_ST, TT_TT,
          TT_TT, WW_SS, ST_ST, TT_TT),
    /* 0xb1 */
    GLYPH(WS_SS, WS_SS, WT_SS, WS_SS,
          WS_SS, WS_SS, WS_SS, WS_SS,
          WS_SS, WS_SS, WS_SS, WS_SS,
          WS_SS, WS_SS, WS_SS, WS_SS),
    /* 0x82 */
    GLYPH(TT_TW, WS_SS, TT_TT, TT_TT,
          TS_TW, WW_SS, ST_WS, TT_TT,
          WW_WW, WW_SS, WS_SS, TT_TT,
          SW_TS, WW_SS, WS_SS, TT_TT),
    /* 0x92 */
    GLYPH(TT_TT, TW_WW, WW_WS, WS_SS,
          TT_TW, WS_WS, WS_WW, TT_WS,
          TW_WW, WW_SS, WS_WS, SS_TT,
          WS_SS, ST_TT, WW_SS, WS_SS),
    /* 0x83 */
    GLYPH(TT_TW, WW_SS, ST_WS, TT_TT,
          WW_SS, WW_SW, SS_WS, TT_TT,
          TW_WW, WW_SW, WS_WS, TT_TT,
          WW_SS, WW_SS, WS_SS, TT_TT),
    /* 0x93 */
    GLYPH(TT_TW, WS_SW, TT_ST, TT_TT,
          TS_TW, SS_WW, ST_ST, TT_TT,
          WW_WW, SW_SW, WS_WS, TT_TT,
          SW_TS, WW_SS, SS_ST, TT_TT),
    /* 0xa2 */
    GLYPH(TT_TT, TW_WS, ST_ST, TT_TT,
          TT_TW, SS_WW, TT_ST, TT_TT,
          WW_WW, SW_SW, WS_WS, TT_TT,
          SW_TS, WW_SS, SS_ST, TT_TT),
    /* 0xb2 */
    GLYPH(WS_SW, WS_SW, WS_SW, WS_SS,
          WS_SW, WS_SW, WS_SW, WS_SS,
          WS_SW, WS_SW, WS_SW, WS_SS,
          WS_SS, WS_SS, WS_SS, WS_SS),
    /* 0xa3 */
    GLYPH(TT_TT, TW_WS, ST_ST, TT_TT,
          TT_WW, SS_SW, TT_WS, TT_TT,
          WW_WW, SW_SW, WS_WS, TT_TT,
          SW_TS, WW_SS, WS_SS, TT_TT),
    /* 0xb3 */
    GLYPH(TT_TT, TW_TW, ST_ST, TT_TT,
          TT_TT, TW_TW, ST_ST, TT_TT,
          TT_TT, TW_TW, ST_ST, TT_TT,
          TT_TT, TW_TW, ST_ST, TT_TT),
    /* 0xc0 */
    GLYPH(TT_TT, TW_TW, ST_ST, TT_TT,
          TT_TT, TW_TW, ST_WW, TT_WW,
          TT_TT, TS_TT, SS_TT, SS_TT,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0xd0 */
    GLYPH(TT_TT, TW_TW, SW_SW, ST_ST,
          TT_WW, TW_WW, SW_WW, ST_WW,
          SS_TT, SS_TT, SS_TT, SS_TT,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0xc1 */
    GLYPH(TT_TT, TW_TW, ST_ST, TT_TT,
          TT_WW, TW_WW, ST_WW, TT_WW,
          SS_TT, SS_TT, SS_TT, SS_TT,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0xd1 */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_WW, TT_WW, TT_WW, TT_WW,
          SS_WW, SS_WW, SS_WW, SS_WW,
          SS_TT, SW_TW, SS_ST, SS_TT),
    /* 0xe0 */
    GLYPH(TT_TW, TT_WS, TT_TW, WS_WS,
          WW_WS, SW_TT, WW_WS, SS_ST,
          WS_WS, TW_WW, WS_SW, TT_ST,
          WW_SS, WS_SS, TW_TS, WS_SS),
    /* 0xf0 */
    GLYPH(WW_WS, WW_SS, WW_SW, ST_ST,
          SS_WW, TT_WW, TS_WW, ST_ST,
          SS_WS, SS_TT, SS_TW, ST_ST,
          WW_SS, WW_SS, WW_SS, ST_ST),
    /* 0xe1 */
    GLYPH(TT_TT, TW_TW, WW_SS, ST_WS,
          TT_TT, WW_WS, SW_WS, WS_SS,
          TW_TW, WS_SW, SW_SW, ST_ST,
          WW_SS, SW_SS, WW_SS, ST_ST),
    /* 0xf1 */
    GLYPH(TT_TT, TW_TW, ST_ST, TT_TT,
          TW_TS, WW_SW, WW_SS, ST_ST,
          TT_TT, TW_TS, ST_ST, TT_TT,
          TW_TS, WW_SS, WW_SS, ST_ST),
    /* 0xc2 */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_WW, TT_WW, TT_WW, TT_WW,
          SS_TT, SW_TW, SS_ST, SS_TT,
          TT_TT, TW_TW, ST_ST, TT_TT),
    /* 0xd2 */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_WW, TT_WW, TT_WW, TT_WW,
          SS_TT, SW_TW, SW_SW, SS_ST,
          TT_TT, TW_TW, SW_SW, ST_ST),
    /* 0xc3 */
    GLYPH(TT_TT, TW_TW, ST_ST, TT_TT,
          TT_TT, TW_TW, ST_WW, TT_WW,
          TT_TT, TW_TW, SS_ST, SS_TT,
          TT_TT, TW_TW, ST_ST, TT_TT),
    /* 0xd3 */
    GLYPH(TT_TT, TW_TW, SW_SW, ST_ST,
          TT_TT, TW_TW, SW_WW, ST_WW,
          TT_TT, TS_TT, SS_TT, SS_TT,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0xe2 */
    GLYPH(WW_SW, WS_WW, TT_WW, TT_WS,
          TW_TW, WS_WS, SS_TT, WS_SS,
          TW_TW, WS_WS, TT_TT, TT_TT,
          TW_TS, WS_SS, TT_TT, TT_TT),
    /* 0xf2 */
    GLYPH(WW_SS, ST_WW, TT_ST, TT_TT,
          TT_TT, SS_WW, WW_SS, ST_ST,
          WW_SS, SS_ST, ST_TT, TT_TT,
          WW_SS, WW_SS, WW_SS, WS_SS),
    /* 0xe3 */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          WW_SS, WW_WS, WW_WS, WS_SS,
          TW_WW, WS_SS, WS_WS, TT_TT,
          WS_SS, ST_TT, WW_SS, WS_SS),
    /* 0xf3 */
    GLYPH(TT_TT, TT_TW, TW_WS, WS_SS,
          TW_TS, WS_SW, SS_WT, TT_TT,
          TT_TT, TS_TT, SW_TS, WS_SS,
          WW_SS, WW_SS, WW_SS, WS_SS),
    /* 0x84 */
    GLYPH(TW_TS, SW_SS, ST_ST, TT_TT,
          WW_SS, WW_SW, ST_WS, TT_TT,
          TW_WW, WW_SW, WS_WS, TT_TT,
          WW_SS, WW_SS, WS_SS, TT_TT),
    /* 0x94 */
    GLYPH(TT_TW, TT_SW, TT_ST, TT_TT,
          TS_TW, SS_WW, ST_ST, TT_TT,
          WW_WW, SW_SW, WS_WS, TT_TT,
          SW_TS, WW_SS, SS_ST, TT_TT),
    /* 0x85 */
    GLYPH(TW_TT, ST_WS, TT_TT, TT_TT,
          WW_SS, WW_SW, ST_WS, TT_TT,
          TW_WW, WW_SW, WS_WS, TT_TT,
          WW_SS, WW_SS, WS_SS, TT_TT),
    /* 0x95 */
    GLYPH(TW_TS, ST_WS, TT_TT, TT_TT,
          TT_TW, SS_WW, TT_ST, TT_TT,
          WW_WW, SW_SW, WS_WS, TT_TT,
          SW_TS, WW_SS, SS_ST, TT_TT),
    /* 0xa4 */
    GLYPH(TW_WS, ST_WW, WS_ST, TT_TT,
          SS_WW, SS_WW, ST_ST, TT_TT,
          WW_WW, SW_SW, WS_WS, TT_TT,
          WW_SS, SW_SS, WS_SS, TT_TT),
    /* 0xb4 */
    GLYPH(TT_TT, TW_TW, ST_ST, TT_TT,
          TT_WW, TW_WW, ST_ST, TT_TT,
          SS_TT, SW_TW, ST_ST, TT_TT,
          TT_TT, TW_TW, ST_ST, TT_TT),
    /* 0xa5 */
    GLYPH(TW_WS, WS_SW, TW_WS, ST_ST,
          SS_WW, TS_WS, SS_TW, TT_WS,
          WW_WW, WW_SW, SW_WW, WS_WS,
          WW_SS, SS_ST, WW_SS, WS_SS),
    /* 0xb5 */
    GLYPH(TT_TT, TW_TW, ST_ST, TT_TT,
          TT_WW, TW_WW, ST_ST, TT_TT,
          SS_WW, SW_WW, ST_ST, TT_TT,
          SS_TT, SW_TW, ST_ST, TT_TT),
    /* 0x86 */
    GLYPH(TW_TT, SW_WS, ST_ST, TT_TT,
          WW_SS, WW_SW, ST_WS, TT_TT,
          TW_WW, WW_SW, WS_WS, TT_TT,
          WW_SS, WW_SS, WS_SS, TT_TT),
    /* 0x96 */
    GLYPH(TT_TW, WS_SW, TT_ST, TT_TT,
          TS_WW, SS_SW, ST_WS, TT_TT,
          WW_WW, SW_SW, WS_WS, TT_TT,
          SW_TS, WW_SS, WS_SS, TT_TT),
    /* 0x87 */
    GLYPH(TW_WW, WW_SW, TT_WS, TT_TT,
          WW_WW, SS_SW, SS_WS, TT_TT,
          SW_TS, WW_WS, SS_ST, TT_TT,
          TW_TS, WS_SS, TT_TT, TT_TT),
    /* 0x97 */
    GLYPH(TW_TS, ST_WS, TT_TT, TT_TT,
          TT_WW, SS_SW, TT_WS, TT_TT,
          WW_WW, SW_SW, WS_WS, TT_TT,
          SW_TS, WW_SS, WS_SS, TT_TT),
    /* 0xa6 */
    GLYPH(WW_SS, WW_SW, ST_WS, TT_TT,
          TW_WW, WW_SW, WS_WS, TT_TT,
          WW_SS, WW_SS, WS_SS, TT_TT,
          WW_SS, WW_SS, WS_SS, TT_TT),
    /* 0xb6 */
    GLYPH(TT_TT, TW_TW, SW_SW, ST_ST,
          TT_WW, TW_WW, SW_SW, ST_ST,
          SS_TT, SW_TW, SW_SW, ST_ST,
          TT_TT, TW_TW, SW_SW, ST_ST),
    /* 0xa7 */
    GLYPH(TW_WW, WW_SW, ST_WS, TT_TT,
          WW_WW, SW_SW, WS_WS, TT_TT,
          SW_TS, WW_SS, SS_ST, TT_TT,
          WW_SS, WW_SS, WS_SS, TT_TT),
    /* 0xb7 */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_WW, TT_WW, TT_WW, TT_ST,
          SS_TT, SW_TW, SW_SW, ST_ST,
          TT_TT, TW_TW, SW_SW, ST_ST),
    /* 0xc4 */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_WW, TT_WW, TT_WW, TT_WW,
          SS_TT, SS_TT, SS_TT, SS_TT,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0xd4 */
    GLYPH(TT_TT, TW_TW, ST_ST, TT_TT,
          TT_TT, TW_TW, ST_WW, TT_WW,
          TT_TT, TW_TW, SS_WW, SS_WW,
          TT_TT, TS_TT, SS_TT, SS_TT),
    /* 0xc5 */
    GLYPH(TT_TT, TW_TW, ST_ST, TT_TT,
          TT_WW, TW_WW, ST_WW, TT_WW,
          SS_TT, SW_TW, SS_ST, SS_TT,
          TT_TT, TW_TW, ST_ST, TT_TT),
    /* 0xd5 */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TW, TT_WW, TT_WW,
          TT_TT, TW_TW, SS_WW, SS_WW,
          TT_TT, TW_TW, SS_ST, SS_TT),
    /* 0xe4 */
    GLYPH(WW_WS, WW_SS, WW_SS, WS_WS,
          TW_TT, ST_WS, TT_TT, SS_TT,
          TW_WS, SS_ST, TT_TT, TT_WS,
          WW_SS, WW_SS, WW_SS, WS_SS),
    /* 0xf4 */
    GLYPH(TT_TT, TW_WS, WS_SW, TT_ST,
          TT_TT, WS_WS, TS_TT, ST_TT,
          TT_TT, WS_WS, TT_TT, TT_TT,
          TT_TT, WS_SS, TT_TT, TT_TT),
    /* 0xe5 */
    GLYPH(TT_TT, TW_WW, WW_SS, WT_ST,
          TW_WW, WW_SS, WS_WW, TT_ST,
          WS_WS, ST_TT, TW_TW, ST_ST,
          SW_TS, WW_SS, WW_SS, ST_ST),
    /* 0xf5 */
    GLYPH(TT_TT, TT_TT, WS_WS, TT_TT,
          TT_TT, TT_TT, WS_WS, TT_TT,
          TT_TW, WS_ST, WS_WS, TT_TT,
          TS_TT, WW_SS, SS_ST, TT_TT),
    /* 0xc6 */
    GLYPH(TT_TT, TW_TW, ST_ST, TT_TT,
          TT_TT, TW_TW, ST_WW, TT_WW,
          TT_TT, TW_TW, SS_WW, SS_WW,
          TT_TT, TW_TW, SS_ST, SS_TT),
    /* 0xd6 */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TW, TT_WW, TT_WW,
          TT_TT, TW_TW, SW_SW, SS_ST,
          TT_TT, TW_TW, SW_SW, ST_ST),
    /* 0xc7 */
    GLYPH(TT_TT, TW_TW, SW_SW, ST_ST,
          TT_TT, TW_TW, SW_SW, ST_WW,
          TT_TT, TW_TW, SW_SW, SS_ST,
          TT_TT, TW_TW, SW_SW, ST_ST),
    /* 0xd7 */
    GLYPH(TT_TT, TW_TW, SW_SW, ST_ST,
          TT_WW, TW_WW, SW_WW, ST_ST,
          SS_TT, SW_TW, SW_SW, ST_ST,
          TT_TT, TW_TW, SW_SW, ST_ST),
    /* 0xe6 */
    GLYPH(TT_TW, TT_ST, TT_WS, TT_TT,
          TW_TW, ST_ST, WS_WS, TT_TT,
          TW_TW, WS_SW, WS_SW, WS_WS,
          TW_TS, SS_ST, SS_TT, SS_TT),
    /* 0xf6 */
    GLYPH(TT_TT, TT_TW, TT_ST, TT_TT,
          TT_WW, TS_WW, ST_WW, TT_WS,
          SS_TT, SS_TW, SS_ST, SS_TT,
          TT_TT, TS_TT, ST_TT, TT_TT),
    /* 0xe7 */
    GLYPH(TT_TW, TT_WW, TT_WS, TT_TT,
          WS_SS, WS_WS, SS_TT, TT_TT,
          TT_TT, WS_WS, TT_WS, TT_TT,
          TT_TT, SW_TS, SS_ST, TT_TT),
    /* 0xf7 */
    GLYPH(TT_TT, TT_TT, TT_TW, TT_ST,
          TW_WS, WW_SS, WS_SS, ST_WS,
          SS_TW, WW_SS, WW_SS, SS_ST,
          TS_TT, ST_TT, TT_TT, TT_TT),
    /* 0x08 */
    GLYPH(WW_WW, WW_WW, WW_WW, WS_WS,
          WW_WW, WW_WS, WW_WW, WS_WS,
          WW_WW, WW_WW, WW_WW, WS_WS,
          WW_SS, WW_SS, WW_SS, WS_SS),
    /* 0x18 */
    GLYPH(TT_TT, TW_WW, ST_WS, TT_TT,
          TW_TS, WW_SW, WW_SS, ST_ST,
          TT_TT, TW_TW, ST_ST, TT_TT,
          TT_TT, TW_TS, ST_ST, TT_TT),
    /* 0x09 */
    GLYPH(TT_TW, WW_SS, WS_SW, TT_ST,
          WS_WS, TT_TT, TS_TT, WS_WS,
          WS_SW, ST_ST, TT_TW, WS_SS,
          TS_TT, WW_SS, WS_SS, ST_TT),
    /* 0x19 */
    GLYPH(TT_TT, TW_TW, ST_ST, TT_TT,
          TT_TT, TW_TW, ST_ST, TT_TT,
          TW_TS, WW_WW, WW_WS, ST_ST,
          TT_TT, SW_TS, SS_ST, TT_TT),
    /* 0x28 ( */
    GLYPH(TT_TT, TT_TW, WS_SS, TT_TT,
          TT_TT, WS_WS, ST_TT, TT_TT,
          TT_TT, WS_SW, TT_ST, TT_TT,
          TT_TT, TS_TT, WS_SS, TT_TT),
    /* 0x38 8 */
    GLYPH(TW_WW, WW_SS, WW_SW, ST_WS,
          WW_SW, ST_WW, TW_WW, WS_SS,
          WW_WW, SS_ST, SW_TW, WS_WS,
          SW_TS, WW_SS, WW_SS, SS_ST),
    /* 0x29 ) */
    GLYPH(TT_TT, TW_TS, ST_WS, TT_TT,
          TT_TT, TT_TT, SW_TW, ST_ST,
          TT_TT, TT_TT, TW_WS, ST_ST,
          TT_TT, TW_TS, SS_ST, TT_TT),
    /* 0x39 9 */
    GLYPH(TW_WW, WW_SS, WW_SW, ST_WS,
          WW_SW, ST_WW, TW_WW, WS_WS,
          TS_WW, SS_ST, SW_TW, WS_WS,
          SW_TS, WW_SS, WW_SS, SS_ST),
    /* 0x0a */
    GLYPH(WW_WS, ST_WW, TW_WS, WS_WS,
          SW_TW, WW_WW, WW_WW, SS_ST,
          TW_WS, WW_WW, WW_WS, ST_WS,
          WW_SS, SS_ST, SW_TS, WS_SS),
    /* 0x1a */
    GLYPH(TT_TT, TT_TT, TT_WS, TT_TT,
          TT_WW, TT_WW, WW_WW, ST_WS,
          SS_TT, SS_TT, WW_WS, SS_ST,
          TT_TT, TT_TT, SS_TT, TT_TT),
    /* 0x0b */
    GLYPH(TT_TT, TW_TS, WW_SW, WS_WS,
          TT_TW, TT_WW, WS_SS, WS_WS,
          WS_WS, SW_TW, ST_ST, SS_TT,
          SW_TS, WS_SS, ST_TT, TT_TT),
    /* 0x1b */
    GLYPH(TT_TT, TT_WS, TT_TT, TT_TT,
          TW_WW, WS_WW, TT_WW, TT_WS,
          SW_TS, WS_WS, SS_TT, SS_TT,
          TT_TT, SS_TT, TT_TT, TT_TT),
    /* 0x2a * */
    GLYPH(TT_TW, TW_SW, ST_SW, TT_ST,
          TS_TT, WW_SW, WS_ST, ST_TT,
          TT_TW, WW_SW, WT_SW, TT_ST,
          TS_TT, SW_TS, SS_ST, ST_TT),
    /* 0x3a : */
    GLYPH(TT_TT, TT_TW, TT_ST, TT_TT,
          TT_TT, TS_TT, ST_TT, TT_TT,
          TT_TT, TT_TW, TT_ST, TT_TT,
          TT_TT, TS_TT, ST_TT, TT_TT),
    /* 0x2b + */
    GLYPH(TT_TT, TW_TW, ST_ST, TT_TT,
          TT_WW, TW_WW, ST_WW, TT_WS,
          SS_TT, SW_TW, SS_ST, SS_TT,
          TT_TT, TW_TS, ST_ST, TT_TT),
    /* 0x3b ; */
    GLYPH(TT_TT, TT_WS, TT_TT, TT_TT,
          TT_TT, SS_TT, TT_TT, TT_TT,
          TT_TT, TT_WS, TT_TT, TT_TT,
          TW_TS, SS_ST, TT_TT, TT_TT),
    /* 0x48 H */
    GLYPH(WW_WW, ST_ST, TW_TW, WS_WS,
          WW_WW, ST_WW, TW_WW, WS_WS,
          WW_WW, SS_ST, SW_TW, WS_WS,
          WW_SS, ST_ST, TW_TS, WS_SS),
    /* 0x58 X */
    GLYPH(WW_SW, ST_WS, TW_WW, WS_SS,
          TS_TT, WW_SW, WS_SS, ST_TT,
          TT_TW, WW_WS, WS_WW, TT_ST,
          WW_SS, SS_ST, TW_TS, WS_SS),
    /* 0x49 I */
    GLYPH(TT_TT, WW_WW, ST_ST, TT_TT,
          TT_TT, WW_WW, ST_ST, TT_TT,
          TT_TT, WW_WW, ST_ST, TT_TT,
          TT_TT, WW_SS, ST_ST, TT_TT),
    /* 0x59 Y */
    GLYPH(WW_WW, ST_ST, TW_TW, WS_WS,
          WW_SW, WS_WW, WW_WW, WS_SS,
          TS_TT, WW_WW, WS_SS, ST_TT,
          TT_TT, WW_SS, ST_ST, TT_TT),
    /* 0x68 h */
    GLYPH(TT_WW, TT_ST, TT_TT, TT_TT,
          WW_WW, ST_WW, TT_ST, TT_TT,
          WW_WW, SW_SW, WS_WS, TT_TT,
          WW_SS, SW_SS, WS_SS, TT_TT),
    /* 0x78 x */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          WW_SW, SW_SW, WS_SS, TT_TT,
          TS_TW, WS_SW, ST_ST, TT_TT,
          WW_SS, SW_SS, WS_SS, TT_TT),
    /* 0x69 i */
    GLYPH(TT_TT, TT_WW, TT_ST, TT_TT,
          TT_TT, SS_WW, ST_ST, TT_TT,
          TT_TT, WW_WW, ST_ST, TT_TT,
          TT_TT, WW_SS, ST_ST, TT_TT),
    /* 0x79 y */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          WW_SW, ST_WS, WW_WS, ST_ST,
          TS_TT, SW_WW, WS_SS, TT_TT,
          WW_SS, WS_SS, ST_TT, TT_TT),
    /* 0x4a J */
    GLYPH(TT_TT, TT_TT, TW_TW, WS_WS,
          TT_WW, TT_ST, TW_TW, WS_WS,
          WW_WW, ST_ST, TW_TW, WS_WS,
          SW_TS, WW_SS, WW_SS, SS_ST),
    /* 0x5a Z */
    GLYPH(WW_SS, WW_SS, WW_WW, WS_SS,
          TT_TT, TW_WW, WS_SS, ST_TT,
          TW_WW, WS_SS, ST_TT, TT_TT,
          WW_SS, WW_SS, WW_SS, WS_SS),
    /* 0x4b K */
    GLYPH(WW_WW, ST_ST, TW_WW, WS_SS,
          WW_WW, SW_WW, WS_ST, TT_TT,
          WW_WW, SW_SS, WS_WW, TT_ST,
          WW_SS, ST_ST, SW_TS, WS_SS),
    /* 0x5b [ */
    GLYPH(TT_TT, WW_WS, ST_ST, TT_TT,
          TT_TT, WS_WS, TT_TT, TT_TT,
          TT_TT, WS_WS, TT_TT, TT_TT,
          TT_TT, WW_SS, ST_ST, TT_TT),
    /* 0x6a j */
    GLYPH(TT_TT, TT_WW, TT_ST, TT_TT,
          TT_TT, SS_WW, ST_ST, TT_TT,
          TT_WS, WW_WW, ST_ST, TT_TT,
          WW_SS, WW_SS, ST_ST, TT_TT),
    /* 0x7a z */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          WW_SS, WW_WW, WS_SS, TT_TT,
          TW_WW, WS_SS, ST_TT, TT_TT,
          WW_SS, WW_SS, WS_SS, TT_TT),
    /* 0x6b k */
    GLYPH(TT_WW, TT_ST, TT_TT, TT_TT,
          WW_WW, ST_SW, WS_SS, TT_TT,
          WW_WW, WW_SW, ST_WS, TT_TT,
          WW_SS, ST_ST, WW_SS, ST_ST),
    /* 0x7b { */
    GLYPH(TT_TT, TW_TW, WS_SS, TT_TT,
          TT_TT, TW_WS, ST_ST, TT_TT,
          TT_TT, SW_TW, ST_ST, TT_TT,
          TT_TT, TW_TS, WS_SS, TT_TT),
    /* 0x0c */
    GLYPH(TT_TW, WW_SS, WS_SW, TT_ST,
          TW_TS, ST_WW, TW_WS, ST_ST,
          TT_WW, SW_WW, SS_WW, TT_WS,
          SS_TT, SW_TS, SS_ST, SS_TT),
    /* 0x1c */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT,
          WS_WS, TT_TT, TT_TT, TT_TT,
          WW_SS, WW_SS, WW_SS, WS_SS),
    /* 0x0d */
    GLYPH(TT_TT, TW_TW, WS_WW, TT_ST,
          TT_TT, TW_TW, SW_SS, WS_WS,
          TW_WW, WW_WW, SW_SS, SS_ST,
          WW_SS, WS_SS, ST_TT, TT_TT),
    /* 0x1d */
    GLYPH(TT_TT, TT_WS, TT_WS, TT_TT,
          TW_WW, WS_WW, WW_WW, ST_WS,
          SW_TS, WS_WS, WW_WS, SS_ST,
          TT_TT, SS_TT, SS_TT, TT_TT),
    /* 0x2c , */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TW_TS, WS_WS, TT_TT,
          TT_TT, WW_SS, SS_ST, TT_TT),
    /* 0x3c < */
    GLYPH(TT_TT, TT_TW, TW_WS, WS_SS,
          TW_WW, WS_SS, SS_TT, TT_TT,
          SW_TS, WS_SW, TT_WS, TT_TT,
          TT_TT, TS_TT, SW_TS, WS_SS),
    /* 0x2d - */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_WW, TT_WW, TT_WW, TT_ST,
          SS_TT, SS_TT, SS_TT, ST_TT,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0x3d = */
    GLYPH(TT_WW, TT_WW, TT_WW, TT_WS,
          SS_TT, SS_TT, SS_TT, SS_TT,
          WW_SS, WW_SS, WW_SS, WS_SS,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0x0e */
    GLYPH(TT_TT, WW_WW, ST_WS, TT_TT,
          TT_TT, WS_WS, WW_TW, ST_ST,
          TT_WW, WS_SS, TW_TW, ST_ST,
          SS_TT, SW_TS, WS_SS, ST_TT),
    /* 0x1e */
    GLYPH(TT_TT, TT_WS, TT_TT, TT_TT,
          TW_WW, WS_WW, TT_WW, TT_WS,
          SW_TS, WS_WS, SS_TT, SS_TT,
          TT_TT, SS_TT, TT_TT, TT_TT),
    /* 0x0f */
    GLYPH(TT_TW, WS_WW, WS_WW, TT_ST,
          WW_SW, SS_ST, SW_TW, WS_SS,
          WW_SW, ST_WW, TW_WW, WS_SS,
          TS_TT, WS_SS, WS_SS, ST_TT),
    /* 0x1f */
    GLYPH(WW_WW, WW_WS, ST_ST, TT_TT,
          WW_WS, WS_SW, TT_ST, TT_TT,
          SS_TT, TS_TT, WS_SW, TT_ST,
          TT_TT, TT_TT, TS_TT, WS_SS),
    /* 0x2e  */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TW, TT_ST, TT_TT,
          TT_TT, TS_TT, ST_TT, TT_TT),
    /* 0x3e > */
    GLYPH(WW_SS, ST_WW, TT_ST, TT_TT,
          TT_TT, SS_TT, WW_SW, ST_WS,
          TT_TT, TT_WW, WW_SS, SS_ST,
          WW_SS, SS_ST, ST_TT, TT_TT),
    /* 0x2f / */
    GLYPH(TT_TT, TT_TT, TT_TW, WS_SS,
          TT_TT, TT_TW, WS_SS, ST_TT,
          TT_TW, WS_SS, ST_TT, TT_TT,
          WS_SS, ST_TT, TT_TT, TT_TT),
    /* 0x3f ? */
    GLYPH(TW_WS, WW_SS, WS_SW, TT_ST,
          WS_SS, TT_TW, TW_WS, ST_ST,
          TT_TT, TW_TS, ST_ST, TT_TT,
          TT_TT, TW_TS, ST_ST, TT_TT),
    /* 0x4c L */
    GLYPH(WW_WW, ST_ST, TT_TT, TT_TT,
          WW_WW, ST_ST, TT_TT, TT_TT,
          WW_WW, ST_ST, TT_TT, TT_TT,
          WW_SS, WW_SS, WW_SS, WS_SS),
    /* 0x5c \ */
    GLYPH(WS_SW, TT_ST, TT_TT, TT_TT,
          TS_TT, WS_SW, TT_ST, TT_TT,
          TT_TT, TS_TT, WS_SW, TT_ST,
          TT_TT, TT_TT, TS_TT, WS_SS),
    /* 0x4d M */
    GLYPH(WS_WW, TT_ST, TT_TW, WS_WS,
          WW_WW, WS_WW, WW_WW, WS_WS,
          WW_WW, SW_SS, SW_SW, WS_WS,
          WW_SS, ST_ST, TW_TS, WS_SS),
    /* 0x5d ] */
    GLYPH(TT_TT, WW_SW, ST_ST, TT_TT,
          TT_TT, TW_TW, ST_ST, TT_TT,
          TT_TT, TW_TW, ST_ST, TT_TT,
          TT_TT, WW_SS, ST_ST, TT_TT),
    /* 0x6c l */
    GLYPH(TT_TT, TT_WW, TT_ST, TT_TT,
          TT_TT, WW_WW, ST_ST, TT_TT,
          TT_TT, WW_WW, ST_ST, TT_TT,
          TT_TT, WW_SS, ST_ST, TT_TT),
    /* 0x7c | */
    GLYPH(TT_TT, TW_TW, ST_ST, TT_TT,
          TT_TT, TW_TW, ST_ST, TT_TT,
          TT_TT, TW_TW, ST_ST, TT_TT,
          TT_TT, TW_TS, ST_ST, TT_TT),
    /* 0x6d m */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          WW_WW, WW_SW, WW_WS, ST_WS,
          WW_WW, SW_SW, WS_WS, WS_WS,
          WW_SS, SW_SS, WS_SS, WS_SS),
    /* 0x7d } */
    GLYPH(TT_TT, TW_TS, WS_WS, TT_TT,
          TT_TT, TT_TT, WS_SW, TT_ST,
          TT_TT, TT_TT, WS_WS, ST_TT,
          TT_TT, TW_TS, WS_SS, TT_TT),
    /* 0x4e N */
    GLYPH(WW_WW, ST_WS, TW_TW, WS_WS,
          WW_WW, WW_SW, SW_SW, WS_WS,
          WW_WW, SW_SS, WW_WW, WS_WS,
          WW_SS, ST_ST, SW_TS, WS_SS),
    /* 0x5e ^ */
    GLYPH(TT_TT, TT_WW, TT_WS, TT_TT,
          TT_TW, WS_SS, WS_SW, TT_ST,
          TW_WS, ST_ST, TW_TS, ST_WS,
          SS_TT, TT_TT, TT_TT, SS_TT),
    /* 0x4f O */
    GLYPH(TW_WW, WW_SS, WS_SW, TT_WS,
          WW_WW, ST_ST, TW_TW, WS_WS,
          WW_WW, ST_ST, TW_TW, WS_WS,
          SW_TS, WW_SS, WW_SS, SS_ST),
    /* 0x5f _ */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT,
          TT_WW, TT_WW, TT_WW, TT_WS,
          SS_TT, SS_TT, SS_TT, SS_TT),
    /* 0x6e n */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          WW_WW, WW_SW, ST_WS, TT_TT,
          WW_WW, SW_SW, WS_WS, TT_TT,
          WW_SS, SW_SS, WS_SS, TT_TT),
    /* 0x7e ~ */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TW_WS, WS_WW, TT_SW, WS_WS,
          WS_SS, SS_TT, WW_SS, SS_ST,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0x6f o */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TW_WW, WW_SW, ST_WS, TT_TT,
          WW_WW, SW_SW, WS_WS, TT_TT,
          SW_TS, WW_SS, SS_ST, TT_TT),
    /* 0x7f */
    GLYPH(TT_TT, TW_WS, ST_WS, TT_TT,
          TW_WS, SS_ST, TW_TT, ST_WS,
          WS_WS, TT_TT, TT_TT, WS_WS,
          WW_SS, WW_SS, WW_SS, WS_SS),
    /* 0x88 */
    GLYPH(TT_TW, WW_SS, ST_WS, TT_TT,
          TW_WW, WW_SS, SS_WS, TT_TT,
          WW_WW, WW_SS, WS_SS, TT_TT,
          SW_TS, WW_SS, WS_SS, TT_TT),
    /* 0x98 */
    GLYPH(WW_SS, ST_ST, WW_SS, ST_ST,
          WW_SW, ST_WS, WW_WS, ST_ST,
          TS_TT, SW_WW, WS_SS, TT_TT,
          WW_SS, WS_SS, ST_TT, TT_TT),
    /* 0x89 */
    GLYPH(TW_TS, ST_ST, WS_SS, TT_TT,
          TW_WW, WW_SS, ST_WS, TT_TT,
          WW_WW, WW_SS, WS_SS, TT_TT,
          SW_TS, WW_SS, WS_SS, TT_TT),
    /* 0x99 */
    GLYPH(TT_TT, WS_SS, WS_SS, TT_TT,
          TW_WW, WW_SS, WW_SW, TT_WS,
          WW_WW, ST_ST, TW_TW, WS_WS,
          SW_TS, WW_SS, WW_SS, SS_ST),
    /* 0xa8 */
    GLYPH(TT_TT, TW_TS, ST_ST, TT_TT,
          TT_TT, TW_TW, ST_WS, TT_TT,
          WS_WS, TS_TT, SW_TW, ST_ST,
          TW_TS, WW_SS, WS_SS, ST_TT),
    /* 0xb8 */
    GLYPH(WW_SS, WW_SW, ST_ST, TT_TT,
          WW_SS, WW_SW, ST_ST, TT_TT,
          TT_TT, TW_TW, ST_ST, TT_TT,
          TT_TT, TW_TW, ST_ST, TT_TT),
    /* 0xa9 */
    GLYPH(WW_WS, WW_SS, WW_SS, WS_SS,
          WS_WS, TT_TT, TT_TT, TT_TT,
          SS_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0xb9 */
    GLYPH(TT_TT, TW_TW, SW_SW, ST_ST,
          TT_WW, TW_WW, SW_SW, ST_ST,
          SS_WW, SS_WW, SW_SW, ST_ST,
          SS_TT, SW_TW, SW_SW, ST_ST),
    /* 0x8a */
    GLYPH(TW_TS, ST_WS, TT_TT, TT_TT,
          TW_WW, WW_SS, ST_WS, TT_TT,
          WW_WW, WW_SS, WS_SS, TT_TT,
          SW_TS, WW_SS, WS_SS, TT_TT),
    /* 0x9a */
    GLYPH(TT_WW, WS_SS, WS_SW, TT_WS,
          WW_WW, ST_ST, TW_TW, WS_WS,
          WW_WW, ST_ST, TW_TW, WS_WS,
          SW_TS, WW_SS, WW_SS, SS_ST),
    /* 0x8b */
    GLYPH(TT_TW, TT_ST, TT_WS, TT_TT,
          TS_TT, ST_WW, SS_ST, TT_TT,
          TT_TT, WW_WW, ST_ST, TT_TT,
          TT_TT, WW_SS, ST_ST, TT_TT),
    /* 0x9b */
    GLYPH(TT_TW, TT_WW, WS_SS, TT_TT,
          WW_WW, SW_WS, WS_SS, TT_TT,
          WW_SW, SW_WW, WS_SS, TT_TT,
          WS_SS, SS_TT, ST_TT, TT_TT),
    /* 0xaa */
    GLYPH(WW_SS, WW_SS, WW_SS, WS_WS,
          TT_TT, TT_TT, TS_TS, WS_WS,
          TT_TT, TT_TT, TS_TT, SS_TT,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0xba */
    GLYPH(TT_TT, TW_TW, SW_SW, ST_ST,
          TT_TT, TW_TW, SW_SW, ST_ST,
          TT_TT, TW_TW, SW_SW, ST_ST,
          TT_TT, TW_TW, SW_SW, ST_ST),
    /* 0xab */
    GLYPH(WS_WS, TT_TW, WS_SS, TT_TT,
          WS_SW, WS_SS, WW_SS, WS_WS,
          WS_SS, ST_TW, WW_SS, WS_SS,
          TT_TT, TW_TS, WW_SS, WS_SS),
    /* 0xbb */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_WW, TT_WW, TT_WW, TT_ST,
          SS_WW, SS_WW, SW_SW, ST_ST,
          SS_TT, SW_TW, SW_SW, ST_ST),
    /* 0xc8 */
    GLYPH(TT_TT, TW_TW, SW_SW, ST_ST,
          TT_TT, TW_TW, SW_SW, ST_WW,
          TT_TT, TW_TW, SS_WW, SS_WW,
          TT_TT, TS_TT, SS_TT, SS_TT),
    /* 0xd8 */
    GLYPH(TT_TT, TW_TW, ST_ST, TT_TT,
          TT_WW, TW_WW, ST_WW, TT_WW,
          SS_WW, SW_WW, SS_WW, SS_WW,
          SS_TT, SW_TW, SS_ST, SS_TT),
    /* 0xc9 */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TW, TT_WW, TT_WW,
          TT_TT, TW_TW, SS_SW, SS_WW,
          TT_TT, TW_TW, SW_SW, SS_ST),
    /* 0xd9 */
    GLYPH(TT_TT, TW_TW, ST_ST, TT_TT,
          TT_WW, TW_WW, ST_ST, TT_TT,
          SS_TT, SS_TT, ST_TT, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0xe8 */
    GLYPH(TT_TW, TW_WW, ST_WW, TT_ST,
          WS_WS, SW_TW, SS_ST, WS_WS,
          WS_SW, TW_WW, ST_WW, WS_SS,
          TS_TT, SW_TS, SS_ST, ST_TT),
    /* 0xf8 */
    GLYPH(TT_TT, TW_WS, ST_WS, TT_TT,
          TT_TT, SW_TS, SS_ST, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0xe9 */
    GLYPH(TT_TW, WW_SS, WT_SW, TT_ST,
          TW_TW, SW_WS, SW_WW, ST_ST,
          TW_TW, SS_ST, SW_TW, ST_ST,
          TS_TT, WW_SS, WS_SS, ST_TT),
    /* 0xf9 */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, WW_WW, WS_WS, TT_TT,
          TT_TT, WW_SS, WS_SS, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0xca */
    GLYPH(TT_TT, TW_TW, SW_SW, ST_ST,
          TT_WW, TW_WW, SW_SW, ST_WW,
          SS_WW, SS_WW, SS_WW, SS_WW,
          SS_TT, SS_TT, SS_TT, SS_TT),
    /* 0xda */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TW, TT_WW, TT_WW,
          TT_TT, TW_TW, SS_ST, SS_TT,
          TT_TT, TW_TW, ST_ST, TT_TT),
    /* 0xcb */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_WW, TT_WW, TT_WW, TT_WW,
          SS_WW, SS_WW, SS_SW, SS_WW,
          SS_TT, SW_TW, SW_SW, SS_ST),
    /* 0xdb */
    GLYPH(TT_TT, WW_WW, WS_WS, TT_TT,
          TT_TT, WW_WW, WS_WS, TT_TT,
          TT_TT, WW_SS, WS_SS, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0xea */
    GLYPH(TW_WS, WW_SS, WW_SS, ST_WS,
          WS_WS, TT_TT, TT_TT, WS_WS,
          SW_TS, WS_WS, WW_WS, SS_ST,
          WW_SS, WS_SS, WW_SS, WS_SS),
    /* 0xfa */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TW, TT_ST, TT_TT,
          TT_TT, TS_TT, ST_TT, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0xeb */
    GLYPH(TT_TT, WW_WS, WS_WW, TT_ST,
          TT_TW, WW_SW, SW_WS, ST_ST,
          WS_WS, TS_TT, WS_WS, TT_TT,
          SW_TS, WW_SS, SS_ST, TT_TT),
    /* 0xfb */
    GLYPH(TT_TT, TT_TW, TT_WW, TT_WS,
          TT_TT, TW_TW, SS_ST, SS_TT,
          WS_SW, TW_SW, ST_ST, TT_TT,
          TS_TT, WS_SS, ST_TT, TT_TT),
    /* 0x8c */
    GLYPH(TT_TW, WW_ST, ST_WS, TT_TT,
          TS_TT, ST_WW, SS_ST, TT_TT,
          TT_TT, WW_WW, ST_ST, TT_TT,
          TT_TT, WW_SS, ST_ST, TT_TT),
    /* 0x9c */
    GLYPH(TW_TW, WW_SW, ST_WS, TT_TT,
          TW_WW, SS_WS, SS_TT, TT_TT,
          SW_TW, SS_SW, TT_WS, TT_TT,
          WS_SS, WW_SS, SS_ST, TT_TT),
    /* 0x8d */
    GLYPH(TT_TT, WS_SW, TT_ST, TT_TT,
          TT_TT, TS_TW, ST_WS, TT_TT,
          TT_TT, TW_TW, WS_WS, TT_TT,
          TT_TT, TW_TS, WS_SS, TT_TT),
    /* 0x9d */
    GLYPH(WS_TW, TT_ST, TT_TW, WS_ST,
          TT_WW, WS_WW, WS_WW, TT_WS,
          SS_WW, SW_WW, SS_WW, SS_WS,
          SS_TT, SW_TS, SS_ST, SS_TT),
    /* 0xac */
    GLYPH(WS_WS, TT_TW, WS_SS, TT_TT,
          WS_SW, WS_SW, SW_SW, ST_ST,
          WS_SS, SW_TW, SW_WW, ST_WS,
          TT_TT, TS_TT, SW_TS, SS_ST),
    /* 0xbc */
    GLYPH(TT_TT, TW_TW, SW_SW, ST_ST,
          TT_WW, TW_WW, SW_SW, ST_ST,
          SS_WW, SS_WW, SW_WW, ST_ST,
          SS_TT, SS_TT, SS_TT, ST_TT),
    /* 0xad */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TW_TS, ST_ST, TT_TT,
          TT_TT, TW_TW, ST_ST, TT_TT,
          TT_TT, TW_TS, ST_ST, TT_TT),
    /* 0xbd */
    GLYPH(TT_TT, TW_TW, SW_SW, ST_ST,
          TT_WW, TW_WW, SW_WW, ST_ST,
          SS_TT, SS_TT, SS_TT, ST_TT,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0x8e */
    GLYPH(TW_TS, ST_ST, WS_SS, TT_TT,
          TT_TW, WW_WS, WS_WW, TT_ST,
          WW_WW, ST_WW, SW_WW, WS_WS,
          WW_SS, SS_ST, SW_TS, WS_SS),
    /* 0x9e */
    GLYPH(WW_WS, WS_WW, TT_ST, TT_TT,
          WS_WW, WW_WS, SW_WW, ST_WS,
          WS_WS, SS_TT, SW_TW, SS_ST,
          WS_SS, TT_TT, TS_TT, WS_SS),
    /* 0x8f */
    GLYPH(TT_TT, TW_WS, ST_WS, TT_TT,
          TT_TW, TW_WW, SS_WW, TT_ST,
          WW_WW, SS_WW, SW_WW, WS_WS,
          WW_SS, SS_ST, SW_TS, WS_SS),
    /* 0x9f */
    GLYPH(TT_TT, TT_TW, WS_SW, TT_ST,
          TT_TT, WW_SW, WS_SS, ST_TT,
          TT_TW, TW_TW, ST_ST, TT_TT,
          TS_TT, WS_SS, ST_TT, TT_TT),
    /* 0xae */
    GLYPH(TT_TT, TT_WS, TT_TW, TT_ST,
          TW_WS, SS_SW, WS_SS, ST_TT,
          SW_TS, SS_WS, WS_SW, TT_ST,
          TT_TT, SS_TT, TS_TT, ST_TT),
    /* 0xbe */
    GLYPH(TT_TT, TW_TW, ST_ST, TT_TT,
          TT_WW, TW_WW, ST_ST, TT_TT,
          SS_WW, SW_WW, ST_ST, TT_TT,
          SS_TT, SS_TT, ST_TT, TT_TT),
    /* 0xaf */
    GLYPH(TT_TW, TT_ST, TT_WS, TT_TT,
          TS_TT, WS_SW, SW_SS, ST_WS,
          TT_TW, WS_SS, SW_WS, SS_ST,
          TS_TT, ST_TT, SS_TT, TT_TT),
    /* 0xbf */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_WW, TT_WW, TT_ST, TT_TT,
          SS_TT, SW_TW, ST_ST, TT_TT,
          TT_TT, TW_TW, ST_ST, TT_TT),
    /* 0xcc */
    GLYPH(TT_TT, TW_TW, SW_SW, ST_ST,
          TT_TT, TW_TW, SW_SW, ST_WW,
          TT_TT, TW_TW, SS_SW, SS_WW,
          TT_TT, TW_TW, SW_SW, ST_ST),
    /* 0xdc */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, WW_WW, WS_WS, TT_TT,
          TT_TT, WW_SS, WS_SS, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0xcd */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_WW, TT_WW, TT_WW, TT_WW,
          SS_WW, SS_WW, SS_WW, SS_WW,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0xdd */
    GLYPH(TT_TT, WW_WW, ST_ST, TT_TT,
          TT_TT, WW_WW, ST_ST, TT_TT,
          TT_TT, WW_WW, ST_ST, TT_TT,
          TT_TT, SS_TT, ST_TT, TT_TT),
    /* 0xec */
    GLYPH(TT_TW, TT_ST, TT_TW, TT_ST,
          WW_WS, WS_WW, WW_WS, WS_WS,
          WW_SW, WS_SS, WW_SW, WS_SS,
          TS_TT, ST_TT, TS_TT, ST_TT),
    /* 0xfc */
    GLYPH(TT_TW, TT_SW, TT_WS, TT_TT,
          TS_TT, WS_WS, SW_TW, ST_ST,
          TT_TT, WS_SS, TW_TW, ST_ST,
          TT_TT, TT_TT, TW_TS, ST_ST),
    /* 0xed */
    GLYPH(TT_TT, TW_WW, ST_WS, TT_TT,
          TW_TW, SW_SW, SW_SW, ST_ST,
          TW_TS, SW_WW, SW_WS, ST_ST,
          TT_TT, SW_TS, SS_ST, TT_TT),
    /* 0xfd */
    GLYPH(TT_TT, WW_SW, ST_ST, TT_TT,
          TT_TT, WS_WW, ST_ST, TT_TT,
          TT_TT, SS_TT, ST_TT, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0xce */
    GLYPH(TT_TT, TW_TW, SW_SW, ST_ST,
          TT_WW, TW_WW, SW_SW, ST_WW,
          SS_WW, SS_WW, SS_SW, SS_WW,
          TT_TT, TW_TW, SW_SW, SS_ST),
    /* 0xde */
    GLYPH(TT_TT, TW_TW, WS_WS, TT_TT,
          TT_TT, TW_TW, WS_WS, TT_TT,
          TT_TT, TW_TW, WS_WS, TT_TT,
          TT_TT, TS_TT, SS_TT, TT_TT),
    /* 0xcf */
    GLYPH(TT_TT, TW_TW, ST_ST, TT_TT,
          TT_WW, TW_WW, ST_WW, TT_WW,
          SS_WW, SS_WW, SS_WW, SS_WW,
          SS_TT, SS_TT, SS_TT, SS_TT),
    /* 0xdf */
    GLYPH(TT_TT, WW_WW, WW_WW, ST_ST,
          TT_TT, WW_SS, WW_SS, ST_ST,
          TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT),
    /* 0xee */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_WW, WW_SS, WW_SS, ST_ST,
          WS_WW, WW_SS, WW_SS, ST_ST,
          SS_TT, WW_SS, WW_SS, ST_ST),
    /* 0xfe */
    GLYPH(TT_TW, TT_WW, TT_WW, TT_ST,
          TW_TW, WW_WW, WW_WW, ST_ST,
          TW_TW, WW_WW, WW_WW, ST_ST,
          TS_TT, SS_TT, SS_TT, ST_TT),
    /* 0xef */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TW, WW_WS, WS_WW, TT_ST,
          TW_WW, SS_ST, TW_TW, ST_WS,
          WS_SS, ST_TT, TT_TT, WS_SS),
    /* 0xff */
    GLYPH(TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT,
          TT_TT, TT_TT, TT_TT, TT_TT),
