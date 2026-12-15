#include "ninja/njcnkvertex.h"

/* transform NJD_CV_VNX vertices, each a position and a packed normal. the
 * normal's x, y and z are signed 10-bit fields at bits 20, 10 and 0. a field's
 * unit is 1 / 512. it stores what njCnkSimpleVertexVN stores */
/* clang-format off */
#pragma inline_asm(njCnkSimpleVertexVNX)
Int njCnkSimpleVertexVNX(CnkVertexParams *params)
{
        SAVE_PACKED_LIGHT
        SIMPLE_LIGHT 16
        MOVA        ?normal_scale,R0
        LDS.L       @R0+,FPUL
?vertex:
        TRANSFORM_XYZ
        UNPACK_NORMAL
        FLDI0       FR11
        FTRV        XMTRX,FV8
        ADD         #16,R5
        PREF        @R5
        SIMPLE_SHADE
        RESTORE_PACKED_REGS
        RESTORE_LIGHT
        .ALIGN      4
?normal_scale:
        .FDATA.S    F'0.001953125
}
/* clang-format on */
