#include "ninja/njcnkvertex.h"

/* the Easy draws' transform of NJD_CV_VN_SH vertices: x, y, z and w, then a
 * normal of four Floats. x to w all go through XMTRX. the normal's fourth Float
 * scales params->ambient where the other lit transforms add it whole */
/* clang-format off */
#pragma inline_asm(njCnkEasyVertexSHVN)
Int njCnkEasyVertexSHVN(CnkVertexParams *params)
{
        SAVE_LIGHT
        OBJECT_LIGHT
        FMOV.S      @R4+,FR0
        FMOV.S      @R4+,FR15
        OPEN_LIT_STREAM 32
        SCREEN_SCALES FR0,FR1,FR2,FR3
        EASY_BEGIN
?vertex:
        TRANSFORM_XYZW
        FMOV        @R3+,DR8
        FMOV        @R3+,DR10
        FIPR        FV12,FV8
        FLDI1       FR7
        ADD         #32,R5
        FDIV        FR6,FR7
        PREF        @R5
        FSCHG
        EASY_SHADE
        RESTORE_LIGHT
}
/* clang-format on */
