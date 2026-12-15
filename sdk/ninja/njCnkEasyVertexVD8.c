#include "ninja/njcnkvertex.h"

/* the Easy draws' transform of NJD_CV_D8 vertices: x, y and z, then a packed
 * ARGB color. the color goes out as the intensity word */
/* clang-format off */
#pragma inline_asm(njCnkEasyVertexVD8)
Int njCnkEasyVertexVD8(CnkVertexParams *params)
{
        OPEN_STREAM 16
        SCREEN_SCALES FR8,FR9,FR10,FR11
        EASY_BEGIN
?vertex:
        FMOV.S      @R3+,FR4
        FMOV.S      @R3+,FR5
        ADD         #16,R5
        FMOV.S      @R3+,FR6
        FLDI1       FR7
        FTRV        XMTRX,FV4
        PREF        @R5
        FLDI1       FR0
        FDIV        FR6,FR0
        FLDI1       FR1
        ADD         #16,R2
        FCMP/GT     FR1,FR6
        FMOV.S      @R3+,FR1
        BT          ?screen
        ADD         #1,R6
?screen:
        EASY_PACK
        RTS
        MOV         R6,R0
}
/* clang-format on */
