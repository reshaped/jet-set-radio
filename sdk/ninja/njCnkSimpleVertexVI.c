#include "ninja/njcnkvertex.h"

/* transform NJD_CV_IN vertices, each x, y, z and a word of two 16-bit
 * intensities. NJS_CNK_SIMPLE_BUF's inten takes the high one's top byte as a
 * gray. the gray has that byte in red, green and blue, under alpha 0xff. spec
 * takes the low one as a signed number times just under 1 / 32768. nx and ny
 * are as njCnkSimpleVertexV leaves them */
/* clang-format off */
#pragma inline_asm(njCnkSimpleVertexVI)
Int njCnkSimpleVertexVI(CnkVertexParams *params)
{
        OPEN_STREAM 16
        SCREEN_SCALES FR0,FR1,FR2,FR3
        PREF        @R5
        MOV         #0,R6
        MOVA        ?intensity_scale,R0
        FMOV.S      @R0,FR9
?vertex:
        TRANSFORM_XYZ
        MOV.L       @R3,R4
        FLDI1       FR8
        ADD         #16,R5
        PREF        @R5
        FDIV        FR6,FR8
        FMOV.S      FR6,@R2
        ADD         #32,R2
        FMOV.S      FR5,@-R2
        FMUL        FR1,FR5
        FMOV.S      FR4,@-R2
        FMUL        FR0,FR4
        SHLR16      R4
        MOV.L       ?rgb,R0
        SHLR8       R4
        MUL.L       R0,R4
        MOV.L       ?alpha,R0
        STS         MACL,R4
        ADD         #-4,R2
        OR          R0,R4
        MOV.L       R4,@-R2
        FLDI1       FR10
        FCMP/GT     FR10,FR6
        BT          ?screen
        ADD         #1,R6
?screen:
        FMOV.S      FR8,@-R2
        FMUL        FR8,FR5
        MOV.L       @R3+,R4
        FMUL        FR8,FR4
        OCBI        @R7
        FADD        FR3,FR5
        FMOV.S      FR5,@-R2
        FADD        FR2,FR4
        FMOV.S      FR4,@-R2
        ADD         #32,R7
        EXTS.W      R4,R4
        LDS         R4,FPUL
        FLOAT       FPUL,FR10
        ADD         #16,R2
        FMUL        FR9,FR10
        FMOV.S      FR10,@R2
        DT          R1
        PREF        @R2
        BF/S        ?vertex
        ADD         #12,R2
        RTS
        MOV         R6,R0
        .RES.W      1
?rgb:
        .DATA.L     H'00010101
?alpha:
        .DATA.L     H'FF000000
?intensity_scale:
        .DATA.L     H'37FFFFFF     ; largest Float below 1/32768
}
/* clang-format on */
