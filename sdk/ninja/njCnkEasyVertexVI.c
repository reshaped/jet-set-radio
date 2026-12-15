#include "ninja/njcnkvertex.h"

/* the Easy draws' transform of NJD_CV_IN vertices: x, y and z, then a word. the
 * word's high half is the intensity, a Sint16 in 32768ths, and its low half
 * goes unread */
/* clang-format off */
#pragma inline_asm(njCnkEasyVertexVI)
Int njCnkEasyVertexVI(CnkVertexParams *params)
{
        OPEN_STREAM 16
        SCREEN_SCALES FR0,FR1,FR2,FR3
        MOVA        ?intensity_scale,R0
        FMOV.S      @R0,FR9
        EASY_BEGIN
        FLDI1       FR11
?vertex:
        TRANSFORM_XYZ
        MOV.L       @R3+,R4
        EASY_RECIPROCAL 16
        SHLR16      R4
        EXTS.W      R4,R4
        LDS         R4,FPUL
        FLOAT       FPUL,FR10
        FMUL        FR9,FR10
        EASY_STORE  FR10
?intensity_scale:
        .DATA.L     H'37FFFFFF     ; largest Float below 1/32768
}
/* clang-format on */
