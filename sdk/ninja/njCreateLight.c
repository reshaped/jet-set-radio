#include <ninja.h>
#include "ninja/njltpower.h"

/* clang-format off */
#pragma inline_asm(njCreateLightPower)
Float njCreateLightPower(Float value, Int step)
{
        LIGHT_POWER
}

/* store the four floats at R5, each times FR4, to the four at R4. it loads all
 * four before it stores one, so R4 may equal R5. it changes no general
 * register but R4 and R5 */
#pragma asm
_light_scale_color:
        .MACRO      SCALE_COMPONENT dest
        FMOV.S      @R5+,\dest
        FMUL        FR4,\dest
        .ENDM
        SCALE_COMPONENT FR3
        SCALE_COMPONENT FR2
        SCALE_COMPONENT FR1
        SCALE_COMPONENT FR0
        FMOV.S      FR3,@R4
        ADD         #4,R4
        FMOV.S      FR2,@R4
        ADD         #4,R4
        FMOV.S      FR1,@R4
        ADD         #4,R4
        RTS
        FMOV.S      FR0,@R4
#pragma endasm

/* R6 and R7 hold &l->ltcal and &l->attr from the ADDs past ?room to the
 * return. the calling convention lets a callee change both, but
 * njCreateLightPower and _light_scale_color leave them */
#pragma inline_asm(njCreateLight)
void njCreateLight(NJS_LIGHT *l, Int type)
{
        .IMPORT     __nj_light_control_
        .IMPORT     __nj_light_material_
        .IMPORT     _njUnitMatrix
        MOV.W       #H'0080,R0
        MOV.L       #__nj_light_control_,R3
        MOV         #32,R1
        MOV.L       @(R0,R3),R2
        CMP/GE      R1,R2
        BF/S        ?room
        MOV         R2,R1
        RTS
        NOP
?room:
        MOV.L       R14,@-R15
        STS.L       PR,@-R15
        MOV         R4,R14
        SHLL2       R1
        ADD         R3,R1
        MOV.L       R4,@R1
        ADD         #1,R2
        MOV.L       R2,@(R0,R3)
        MOV.W       #H'0124,R7
        MOV.W       #H'0060,R6
        ADD         R4,R7
        ADD         R4,R6
        FLDI1       FR11
        MOV         #1,R1
        FMOV.S      FR11,FR10
        MOV         #88,R3
        FLDI0       FR9
        ADD         R4,R3
        FNEG        FR10
        MOV.L       R1,@R3
        ADD         #-4,R3
        FMOV.S      FR10,@R3
        FMOV.S      FR9,@-R3
        FMOV.S      FR9,@-R3
        FMOV.S      FR9,@-R3
        FMOV.S      FR9,@-R3
        FMOV.S      FR9,@-R3
; Set the outer and inner cone angles to 30 and 10 degrees. FR3 holds
; the far radius of 65535. FR2 and FR1 take specular and ambient intensity.
        MOV.W       #H'1555,R2
        MOV.W       #H'071C,R1
        MOVA        #H'477FFF00,R0
        FMOV.S      @R0,FR3
        MOVA        #H'3E999999,R0
        FMOV.S      @R0,FR2
        MOV         #48,R3
        ADD         R7,R3
        MOVA        #H'3E4CCCCC,R0
        FMOV.S      @R0,FR1
        FMOV.S      FR11,@R3
        FMOV.S      FR11,@-R3
        FMOV.S      FR11,@-R3
        FMOV.S      FR9,@-R3
        MOV.L       R2,@-R3
        MOV.L       R1,@-R3
        ADD         #-4,R3
        FMOV.S      FR3,@-R3
        FMOV.S      FR11,@-R3
        FMOV.S      FR2,@-R3
        FMOV.S      FR11,@-R3
        FMOV.S      FR1,@-R3
        MOV.L       R5,@-R3
        MOV         #68,R3
        ADD         R6,R3
        FMOV.S      FR10,@R3
        FMOV.S      FR9,@-R3
        FMOV.S      FR9,@-R3
        FMOV.S      FR9,@-R3
        FMOV.S      FR9,@-R3
        FMOV.S      FR9,@-R3
; Cache the squared radii and squared cosines used in the lighting tests.
        MOV         #16,R0
        FMOV.S      @(R0,R7),FR4
        MOV         #20,R0
        FMOV.S      @(R0,R7),FR3
        FMUL        FR4,FR4
        FMUL        FR3,FR3
        MOV         #8,R0
        FMOV.S      FR4,@(R0,R6)
        MOV         #12,R0
        FMOV.S      FR3,@(R0,R6)
        LDS         R1,FPUL
        FSCA        FPUL,DR0
        LDS         R2,FPUL
        FSCA        FPUL,DR2
        FMUL        FR1,FR1
        FMUL        FR3,FR3
        MOV         #16,R0
        FMOV.S      FR1,@(R0,R6)
        MOV         #20,R0
        FMOV.S      FR3,@(R0,R6)
; The distance multiplier is 1 / (far - near) and its bias is far times
; that multiplier. Keep the packed angles for spotlight interpolation.
        MOV         #16,R0
        FMOV.S      @(R0,R7),FR4
        MOV         #20,R0
        FMOV.S      @(R0,R7),FR3
        FSUB        FR3,FR4
        FNEG        FR4
        FLDI1       FR2
        FDIV        FR4,FR2
        FMUL        FR2,FR3
        MOV         #24,R0
        FMOV.S      FR2,@(R0,R6)
        MOV         #28,R0
        FMOV.S      FR3,@(R0,R6)
        MOV         #44,R0
        MOV.W       R2,@(R0,R6)
        ADD         #2,R0
        MOV.W       R1,@(R0,R6)
        MOV.L       #__nj_light_material_+48,R3
        FMOV.S      @R3,FR4
        FTRC        FR4,FPUL
        MOV         #40,R0
        STS         FPUL,R1
        MOV.L       R1,@(R0,R6)
        MOV         #36,R0
        FMOV.S      FR11,@(R0,R6)
        MOV.W       #H'0088,R2
        CMP/EQ      R2,R5
        BT          ?spot_rate
        MOV.W       #H'00C8,R1
        CMP/EQ      R1,R5
        BF          ?power_rate
?spot_rate:
        MOV         #20,R0
        FMOV.S      @(R0,R6),FR3
        ADD         #-4,R0
        FMOV.S      @(R0,R6),FR2
        FSUB        FR3,FR2
        FMUL        FR2,FR2
        FSRRA       FR2
        BRA         ?rate
        ADD         #16,R0
?power_rate:
        MOV         #40,R0
        MOV.L       @(R0,R6),R4
        ADD         #-24,R0
        BSR         _njCreateLightPower
        FMOV.S      @(R0,R6),FR4
        FMOV.S      FR0,FR2
        FMUL        FR2,FR2
        FSRRA       FR2
        MOV         #32,R0
?rate:
        FMOV.S      FR2,@(R0,R6)
        MOV         #36,R0
        MOV         #84,R4
        MOV         #36,R5
        FMOV.S      @(R0,R6),FR4
        ADD         R7,R5
        BSR         _light_scale_color
        ADD         R6,R4
; Scale the attenuated color by each of the three material intensities.
        .MACRO      MAKE_COLOR intensity,out
        MOV         #\intensity,R0
        MOV         #84,R5
        MOV         #\out,R4
        FMOV.S      @(R0,R7),FR4
        ADD         R6,R5
        BSR         _light_scale_color
        ADD         R5,R4
        .ENDM
        MAKE_COLOR  4,16
        MAKE_COLOR  8,32
        MAKE_COLOR  12,48
        MOV.L       #_njUnitMatrix,R2
        MOV         R14,R4
        LDS.L       @R15+,PR
        MOV.L       @R15+,R14
        JMP         @R2
        ADD         #0,R4
}
/* clang-format on */
