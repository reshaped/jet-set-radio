#include "ninja/njcnkvertex.h"

/* transform NJD_CV_VNX_D8 vertices, each a position, a packed normal and a
 * 32-bit color. NJS_CNK_SIMPLE_BUF's inten takes the color as it is. spec, nx
 * and ny are as njCnkSimpleVertexVNX leaves them */
/* clang-format off */
#pragma inline_asm(njCnkSimpleVertexVNXD8)
Int njCnkSimpleVertexVNXD8(CnkVertexParams *params)
{
        SAVE_PACKED_LIGHT
        SIMPLE_LIGHT 20
        MOVA        ?normal_scale,R0
        LDS.L       @R0+,FPUL
?vertex:
        TRANSFORM_XYZ
        UNPACK_NORMAL
        FLDI0       FR11
        FTRV        XMTRX,FV8
        ADD         #20,R5
        PREF        @R5
        MOV.L       @R3+,R4
        SIMPLE_DOT
        FMUL        FR7,FR4
        ADD         #-4,R2
        FCMP/GT     FR10,FR6
        MOV.L       R4,@-R2
        SIMPLE_SPECULAR
        FMUL        FR11,FR11
        ADD         #32,R7
        ADD         #16,R2
        FMUL        FR10,FR11
        STORE_SPECULAR
        RESTORE_PACKED_REGS
        RESTORE_LIGHT
        .ALIGN      4
?normal_scale:
        .FDATA.S    F'0.001953125
}
/* clang-format on */
