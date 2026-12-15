#include "ninja/njcnkvertex.h"

/* transform NJD_CV_VN_IN vertices, each a position, a normal and a word of
 * two 16-bit intensities. NJS_CNK_SIMPLE_BUF's inten takes the gray
 * njCnkSimpleVertexVI makes of the high one. the low one is dropped. spec, nx
 * and ny are as njCnkSimpleVertexVN leaves them */
/* clang-format off */
#pragma inline_asm(njCnkSimpleVertexVNI)
Int njCnkSimpleVertexVNI(CnkVertexParams *params)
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
        MOV.L       @R3+,R4
        SHLR16      R4
        MOV.L       ?rgb,R8
        SHLR8       R4
        MUL.L       R8,R4
        MOV.L       ?alpha,R8
        STS         MACL,R4
        OR          R8,R4
        NORMAL_DEPTH 28
        SIMPLE_DOT
        ADD         #-4,R2
        FMUL        FR7,FR4
        FCMP/GT     FR10,FR6
        MOV.L       R4,@-R2
        SIMPLE_SPECULAR
        ADD         #16,R2
        FMUL        FR11,FR11
        ADD         #32,R7
        FMUL        FR10,FR11
        STORE_SPECULAR
        MOV.L       @R15+,R8
        RESTORE_LIGHT
?rgb:
        .DATA.L     H'00010101
?alpha:
        .DATA.L     H'FF000000
}
/* clang-format on */
