#include "ninja/njcnkvertex.h"

/* transform NJD_CV_VN_S5 vertices, each a position, a normal and a word of
 * two RGB565 colors. NJS_CNK_SIMPLE_BUF's inten takes the high one as
 * 0xffRRGGBB, each channel's low bits 0. the low one is dropped. spec, nx and
 * ny are as njCnkSimpleVertexVN leaves them */
/* clang-format off */
#pragma inline_asm(njCnkSimpleVertexVNS5)
Int njCnkSimpleVertexVNS5(CnkVertexParams *params)
{
        FMOV.S      FR15,@-R15
        FMOV.S      FR14,@-R15
        FMOV.S      FR13,@-R15
        FMOV.S      FR12,@-R15
        MOV.L       R8,@-R15
        FMOV.S      @R4+,FR12
        FMOV.S      @R4+,FR13
        FMOV.S      @R4+,FR14
        FLDI0       FR15
        SIMPLE_LIGHT 28
?vertex:
        TRANSFORM_XYZ
        NORMAL_XYZ
        COLOR_565
        MOV         R8,R4
        NORMAL_DEPTH 28
        SIMPLE_DOT
        FMUL        FR7,FR4
        ADD         #-4,R2
        FCMP/GT     FR10,FR6
        MOV.L       R4,@-R2
        SIMPLE_SPECULAR
        FMUL        FR11,FR11
        ADD         #32,R7
        FMUL        FR10,FR11
        ADD         #16,R2
        STORE_SPECULAR
        MOV.L       @R15+,R8
        RESTORE_LIGHT
?alpha:
        .DATA.L     H'0000FF00
}
/* clang-format on */
