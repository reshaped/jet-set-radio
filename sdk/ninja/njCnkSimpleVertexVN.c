#include "ninja/njcnkvertex.h"

/* transform NJD_CV_VN vertices, each a position and a normal.
 * NJS_CNK_SIMPLE_BUF's inten is the dot product of the transformed normal and
 * params->light, times params->scale. spec is inten to the 17th power, and nx
 * and ny take the transformed normal's x and y. it returns how many vertices
 * have a z under 1. the other transforms count a z of 1 too */
/* clang-format off */
#pragma inline_asm(njCnkSimpleVertexVN)
Int njCnkSimpleVertexVN(CnkVertexParams *params)
{
        SAVE_LIGHT
        FMOV.S      @R4+,FR0
        ADD         #4,R4
        OPEN_LIT_STREAM 24
        SCREEN_SCALES FR8,FR9,FR10,FR11
        PREF        @R5
        MOV         #0,R6
        MOV         #0,R0
?vertex:
        TRANSFORM_XYZ
        FMOV.S      @R3+,FR0
        FMOV.S      @R3+,FR1
        FMOV.S      @R3+,FR2
        FLDI0       FR3
        FTRV        XMTRX,FV0
        ADD         #24,R5
        PREF        @R5
        FMOV.S      FR6,@R2
        ADD         #32,R2
        FMOV.S      FR1,@-R2
        FIPR        FV12,FV0
        FMOV.S      FR0,@-R2
        FLDI1       FR0
        FDIV        FR6,FR0
        FMOV        FR10,FR1
        ADD         #-4,R2
        FMOV        FR11,FR2
        FLDI1       FR7
        FMUL        FR9,FR5
        FCMP/GT     FR6,FR7
        FMOV        FR3,FR7
        FMUL        FR8,FR4
        FMOV.S      FR3,@-R2
        FMUL        FR7,FR7
        ADDC        R6,R0
        FMUL        FR7,FR7
        FMAC        FR0,FR5,FR2
        FMOV.S      FR0,@-R2
        FMUL        FR7,FR7
        FMOV.S      FR2,@-R2
        FMAC        FR0,FR4,FR1
        DT          R1
        FMOV.S      FR1,@-R2
        FMUL        FR7,FR7
        OCBI        @R7
        FMUL        FR3,FR7
        ADD         #16,R2
        FMOV.S      FR7,@R2
        ADD         #32,R7
        PREF        @R2
        BF/S        ?vertex
        ADD         #12,R2
        FMOV.S      @R15+,FR12
        FMOV.S      @R15+,FR13
        FMOV.S      @R15+,FR14
        RTS
        FMOV.S      @R15+,FR15
}
/* clang-format on */
