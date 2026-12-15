/* clang-format off */
#ifndef __clang__
#include <ninja.h>

/* the body builds the reflection R on its stack, and passes R and m to
 * njMultiMatrix. n is pl's normal, and p is its point. R's upper 3 x 3 is the
 * unit matrix less 2 * n * n^T. its translation is 2 * (p . n) * n */
#pragma inline_asm(njMirror)
void njMirror(NJS_MATRIX *m, NJS_PLANE *pl)
{
        .IMPORT     _njMultiMatrix
        STS.L       PR,@-R15
        MOV         R15,R6
        ADD         #-64,R15
        FMOV.S      @R5+,FR0
        FMOV.S      @R5+,FR1
        FMOV.S      @R5+,FR2
        FMOV.S      @R5+,FR3
        FMOV.S      @R5+,FR4
        FMOV.S      @R5+,FR5
        FMUL        FR3,FR0
        MOV         R6,R5
        FLDI1       FR9
        FMUL        FR4,FR1
        FLDI1       FR10
        FMUL        FR5,FR2
        FMOV.S      FR3,FR6
        FADD        FR9,FR10
        FMOV.S      FR4,FR7
        FADD        FR0,FR2
        FMOV.S      FR5,FR8
        FADD        FR1,FR2
        FMUL        FR10,FR2
        FMOV.S      FR9,@-R5
        FMUL        FR2,FR8
        FNEG        FR10
        FMOV.S      FR5,FR11
        FMUL        FR2,FR7
        FMOV.S      FR8,@-R5
        FMUL        FR2,FR6
        FMOV.S      FR7,@-R5
        FMOV.S      FR6,@-R5
        FLDI0       FR7
        FMOV.S      FR7,@-R5
        FMUL        FR11,FR11
        FMUL        FR10,FR11
        FMOV.S      FR4,FR8
        FADD        FR9,FR11
        FMOV.S      FR11,@-R5
        FMUL        FR5,FR8
        FMOV.S      FR3,FR6
        FMUL        FR10,FR8
        FMOV.S      FR8,@-R5
        FMUL        FR5,FR6
        FMOV.S      FR4,FR0
        FMUL        FR10,FR6
        FMOV.S      FR6,@-R5
        FMOV.S      FR7,@-R5
        FMUL        FR0,FR0
        FMOV.S      FR8,@-R5
        FMUL        FR10,FR0
        FADD        FR9,FR0
        FMOV.S      FR0,@-R5
        FMUL        FR3,FR4
        FMUL        FR10,FR4
        FMOV.S      FR4,@-R5
        FMOV.S      FR7,@-R5
        FMUL        FR3,FR3
        FMOV.S      FR6,@-R5
        FMOV.S      FR4,@-R5
        FMUL        FR10,FR3
        MOV.L       #_njMultiMatrix,R3
        FADD        FR9,FR3
        FMOV.S      FR3,@-R5
        JSR         @R3
        NOP
        ADD         #64,R15
        LDS.L       @R15+,PR
        RTS
        NOP
}
#endif
/* clang-format on */
