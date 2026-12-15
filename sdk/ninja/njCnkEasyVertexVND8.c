#include "ninja/njcnkvertex.h"

/* the Easy draws' transform of NJD_CV_VN_D8 vertices: x, y and z, a normal,
 * then a packed ARGB color. it steps over the normal, and the color goes out
 * unlit as the intensity word */
/* clang-format off */
#pragma inline_asm(njCnkEasyVertexVND8)
Int njCnkEasyVertexVND8(CnkVertexParams *params)
{
        OPEN_STREAM 16
        SCREEN_SCALES FR8,FR9,FR10,FR11
        EASY_BEGIN
?vertex:
        FMOV.S      @R3+,FR4
        FMOV.S      @R3+,FR5
        ADD         #28,R5
        FMOV.S      @R3+,FR6
        FLDI1       FR7
        FTRV        XMTRX,FV4
        PREF        @R5
        FLDI1       FR0
        ADD         #12,R3
        FDIV        FR6,FR0
        FLDI1       FR2
        ADD         #16,R2
        FCMP/GT     FR2,FR6
        FMOV.S      @R3+,FR1
        BT          ?screen
        ADD         #1,R6
?screen:
        EASY_PACK
        RTS
        MOV         R6,R0
}
/* clang-format on */
