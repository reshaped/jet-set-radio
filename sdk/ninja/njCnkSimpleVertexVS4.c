#include "ninja/njcnkvertex.h"

/* transform NJD_CV_S4 vertices, each x, y, z and a color word. the word's
 * high half is an ARGB4444 color and its low half an RGB565 one.
 * NJS_CNK_SIMPLE_BUF's inten takes the ARGB4444 color, each nibble times 17.
 * the RGB565 one is dropped. spec, nx and ny are as njCnkSimpleVertexV leaves
 * them */
/* clang-format off */
#pragma inline_asm(njCnkSimpleVertexVS4)
Int njCnkSimpleVertexVS4(CnkVertexParams *params)
{
        MOV.L       R8,@-R15
        MOV.L       R9,@-R15
        OPEN_STREAM 16
        SCREEN_SCALES FR0,FR1,FR2,FR3
        PREF        @R5
        MOV         #0,R6
?vertex:
        TRANSFORM_XYZ
        FLDI1       FR8
        ADD         #16,R5
        PREF        @R5
        FDIV        FR6,FR8
        FMOV.S      FR6,@R2
        ADD         #32,R2
        COLOR_4444
        FMOV.S      FR5,@-R2
        FMUL        FR1,FR5
        FMOV.S      FR4,@-R2
        FMUL        FR0,FR4
        FLDI1       FR10
        ADD         #-4,R2
        FCMP/GT     FR10,FR6
        MOV.L       R4,@-R2
        BT          ?screen
        ADD         #1,R6
?screen:
        FMOV.S      FR8,@-R2
        FMUL        FR8,FR5
        FLDI0       FR9
        FMUL        FR8,FR4
        OCBI        @R7
        FADD        FR3,FR5
        FMOV.S      FR5,@-R2
        FADD        FR2,FR4
        FMOV.S      FR4,@-R2
        ADD         #16,R2
        ADD         #32,R7
        FMOV.S      FR9,@R2
        DT          R1
        PREF        @R2
        BF/S        ?vertex
        ADD         #12,R2
        MOV.L       @R15+,R9
        MOV.L       @R15+,R8
        RTS
        MOV         R6,R0
}
/* clang-format on */
