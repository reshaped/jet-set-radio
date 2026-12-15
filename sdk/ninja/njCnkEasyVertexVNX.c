#include "ninja/njcnkvertex.h"

/* the Easy draws' transform of NJD_CV_VNX vertices: x, y and z, then a word
 * that packs the normal. the normal's x, y and z are signed 10-bit fields in
 * 512ths. they start at bits 20, 10 and 0 */
/* clang-format off */
#pragma inline_asm(njCnkEasyVertexVNX)
Int njCnkEasyVertexVNX(CnkVertexParams *params)
{
        SAVE_PACKED_LIGHT
        OBJECT_LIGHT
        FMOV.S      @R4+,FR0
        FMOV.S      @R4+,FR15
        OPEN_LIT_STREAM 16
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
        EASY_SHADE
        RESTORE_PACKED_REGS
        RESTORE_LIGHT
        .ALIGN      4
?normal_scale:
        .FDATA.S    F'0.001953125
}
/* clang-format on */
