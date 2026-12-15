#ifndef NJLTPOWER_H
#define NJLTPOWER_H

/* a function body that raises FR4 to a power and returns it in FR0. the step
 * in R4 selects the power. steps 0 to 3 give 0, 0.5, 1 and 1.5. each step from
 * 4 to 16 gives twice the power of the step two before it. so steps 4 and 5
 * give 2 and 3, and steps 15 and 16 give 96 and 128. any other step, read as
 * unsigned, gives 128 too */
/* clang-format off */
#pragma asm
        .MACRO      LIGHT_POWER
        MOV         #17,R1
        CMP/HS      R1,R4
        BT          ?P16
        SHLL        R4
        MOVA        ?STEPS,R0
        MOV.W       @(R0,R4),R0
        BRAF        R0
        NOP
?STEPS:
        .DATA.W     ?P0-?STEPS
        .DATA.W     ?P1-?STEPS
        .DATA.W     ?P2-?STEPS
        .DATA.W     ?P3-?STEPS
        .DATA.W     ?P4-?STEPS
        .DATA.W     ?P5-?STEPS
        .DATA.W     ?P6-?STEPS
        .DATA.W     ?P7-?STEPS
        .DATA.W     ?P8-?STEPS
        .DATA.W     ?P9-?STEPS
        .DATA.W     ?P10-?STEPS
        .DATA.W     ?P11-?STEPS
        .DATA.W     ?P12-?STEPS
        .DATA.W     ?P13-?STEPS
        .DATA.W     ?P14-?STEPS
        .DATA.W     ?P15-?STEPS
        .DATA.W     ?P16-?STEPS
?P0:
        RTS
        FLDI1       FR0
?P1:
        FMOV.S      FR4,FR0
        RTS
        FSQRT       FR0
?P3:
        FMOV.S      FR4,FR0
        FSQRT       FR4
        RTS
        FMUL        FR4,FR0
?P15:
        FMUL        FR4,FR4
?P13:
        FMUL        FR4,FR4
?P11:
        FMUL        FR4,FR4
?P9:
        FMUL        FR4,FR4
?P7:
        FMUL        FR4,FR4
?P5:
        FMOV.S      FR4,FR0
        FMUL        FR4,FR0
        RTS
        FMUL        FR4,FR0
?P16:
        FMUL        FR4,FR4
?P14:
        FMUL        FR4,FR4
?P12:
        FMUL        FR4,FR4
?P10:
        FMUL        FR4,FR4
?P8:
        FMUL        FR4,FR4
?P6:
        FMUL        FR4,FR4
?P4:
        FMUL        FR4,FR4
?P2:
        FMOV.S      FR4,FR0
        RTS
        NOP
        .ENDM
#pragma endasm
/* clang-format on */

#endif
