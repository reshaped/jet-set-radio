#include "ninja/njcnkvertex.h"

/* transform NJD_CV_S5 vertices, each x, y, z and a word of two RGB565 colors.
 * NJS_CNK_SIMPLE_BUF's inten takes the high one as 0xffRRGGBB, each channel's
 * low bits 0. the low one is dropped. spec, nx and ny are as
 * njCnkSimpleVertexV leaves them */
/* clang-format off */
#pragma inline_asm(njCnkSimpleVertexVS5)
Int njCnkSimpleVertexVS5(CnkVertexParams *params)
{
        MOV.L       R8,@-R15
        OPEN_STREAM 16
        SCREEN_SCALES FR0,FR1,FR2,FR3
        PREF        @R5
        MOV         #0,R6
?vertex:
        TRANSFORM_XYZ
        SIMPLE_RECIPROCAL 16
        COLOR_565
        FLDI0       FR9
        MOV         R8,R4
        FMOV.S      FR5,@-R2
        FMUL        FR1,FR5
        FMOV.S      FR4,@-R2
        FMUL        FR0,FR4
        FMOV.S      FR9,@-R2
        FLDI1       FR10
        FCMP/GT     FR10,FR6
        MOV.L       R4,@-R2
        BT          ?screen
        ADD         #1,R6
?screen:
        FMOV.S      FR8,@-R2
        FMUL        FR8,FR5
        FMUL        FR8,FR4
        OCBI        @R7
        FADD        FR3,FR5
        FMOV.S      FR5,@-R2
        FADD        FR2,FR4
        FMOV.S      FR4,@-R2
        ADD         #32,R7
        DT          R1
        FMOV.S      FR6,@-R2
        PREF        @R2
        BF/S        ?vertex
        ADD         #32,R2
        MOV.L       @R15+,R8
        RTS
        MOV         R6,R0
        .RES.W      1
?alpha:
        .DATA.L     H'0000FF00
}
/* clang-format on */
