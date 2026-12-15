#include "ninja/njcnkvertex.h"

/* the Easy draws' transform of vertices laid out as NJD_CV_VNX's, then a word
 * it steps over */
/* clang-format off */
#pragma inline_asm(njCnkEasyVertexVNX1)
Int njCnkEasyVertexVNX1(CnkVertexParams *params)
{
        SAVE_PACKED_LIGHT
        OBJECT_LIGHT
        FMOV.S      @R4+,FR0
        FMOV.S      @R4+,FR15
        OPEN_LIT_STREAM 20
        SCREEN_SCALES FR0,FR1,FR2,FR3
        MOVA        ?normal_scale,R0
        LDS.L       @R0+,FPUL
        EASY_BEGIN
?vertex:
        TRANSFORM_XYZ
        UNPACK_NORMAL
        FLDI1       FR11
        FIPR        FV12,FV8
        ADD         #16,R5
        PREF        @R5
        ADD         #4,R3
        EASY_SHADE
        RESTORE_PACKED_REGS
        RESTORE_LIGHT
        .ALIGN      4
?normal_scale:
        .FDATA.S    F'0.001953125
}
/* clang-format on */
