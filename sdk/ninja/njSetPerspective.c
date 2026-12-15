#include <ninja.h> /* NOLINT(misc-include-cleaner) */

/* clang-format off */
#pragma inline_asm(njSetPerspective)
void njSetPerspective(Angle ang)
{
        .IMPORT     __nj_screen_
        .IMPORT     _njTan
; the byte offset of w in NJS_SCREEN, after dist
SC_W:           .EQU    4
        STS.L       PR,@-R15
        MOV.L       #_njTan,R3
        JSR         @R3
        SHAR        R4
        MOV.L       #__nj_screen_+SC_W,R3
        FMOV        FR0,FR3
        FMOV.S      @R3,FR2
        FADD        FR3,FR0
        FDIV        FR0,FR2
        ADD         #-SC_W,R3
        LDS.L       @R15+,PR
        RTS
        FMOV.S      FR2,@R3
}
/* clang-format on */
