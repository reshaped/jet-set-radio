#include "ninja/njcnkeasy.h"

/* send the strips of list as njCnkEasyPolygon does, as textured vertices.
 * each index is followed by its vertex's U and V, two Sint16s, which go out
 * times uv_scale. a vertex's base intensity is its intensity, and its offset
 * intensity is that less 1 */
/* clang-format off */
#pragma inline_asm(njCnkEasyTexture)
Uint32 *njCnkEasyTexture(Sint16 *list, EasyVertex *vertices, Uint32 count,
                         Uint32 *sq, Float uv_scale)
{
        MOV.L       R10,@-R15
        MOV.L       R9,@-R15
        MOV.L       R8,@-R15
        BEGIN_STRIPS FR10
        FLDI1       FR11
?strip:
        MOV.W       @R4+,R2
        MOV.W       @R4+,R8
        SHLL2       R8
        MOV.W       @R4+,R9
        SHLL2       R8
        LDS         R9,FPUL
        CMP/PZ      R2
        FLOAT       FPUL,FR6
        ADD         R5,R8
        FMUL        FR4,FR6
        PREF        @R8
        BT          ?first
        NEG         R2,R2
?first:
        MOV.W       @R4+,R9
        ADD         R2,R0
        LDS         R9,FPUL
        FMOV.S      @R8+,FR1
        FLOAT       FPUL,FR7
        FMOV.S      @R8+,FR2
        FMUL        FR4,FR7
        ADD         R2,R1
        FMOV.S      @R8+,FR3
        ADD         #-2,R2
        FMOV.S      @R8+,FR8
        MOV.W       @R4+,R8
        SHLL2       R8
        FMOV        FR5,FR0
        SHLL2       R8
        FMOV        FR8,FR9
        FSCHG
        ADD         R5,R8
        PREF        @R8
        FSUB        FR11,FR9
        ADD         #32,R7
        FMOV        DR8,@-R7
        MOV.W       @R4+,R9
        FMOV        DR6,@-R7
        LDS         R9,FPUL
        FMOV        DR2,@-R7
        FLOAT       FPUL,FR6
        FMOV        DR0,@-R7
        FMUL        FR4,FR6
        PREF        @R7
        ADD         #32,R7
        FSCHG
        MOV.W       @R4+,R9
        FMOV.S      @R8+,FR1
        LDS         R9,FPUL
        FMOV.S      @R8+,FR2
        FLOAT       FPUL,FR7
        FMOV.S      @R8+,FR3
        FMUL        FR4,FR7
        FMOV.S      @R8+,FR8
        FMOV        FR8,FR9
?triangle:
        MOV.W       @R4+,R8
        SHLL2       R8
        MOV.W       @R4+,R9
        SHLL2       R8
        MOV.W       @R4+,R10
        ADD         R5,R8
        FSCHG
        PREF        @R8
        FSUB        FR11,FR9
        ADD         #32,R7
        FMOV        DR8,@-R7
        LDS         R9,FPUL
        FMOV        DR6,@-R7
        FLOAT       FPUL,FR6
        FMOV        DR2,@-R7
        FMUL        FR4,FR6
        FMOV        DR0,@-R7
        LDS         R10,FPUL
        FLOAT       FPUL,FR7
        PREF        @R7
        FSCHG
        ADD         R6,R4
        FMOV.S      @R8+,FR1
        ADD         #32,R7
        FMOV.S      @R8+,FR2
        FMUL        FR4,FR7
        FMOV.S      @R8+,FR3
        DT          R2
        FMOV.S      @R8+,FR8
        BF/S        ?triangle
        FMOV        FR8,FR9
        ADD         #32,R7
        FMOV        FR10,FR0
        FSUB        FR11,FR9
        FSCHG
        FMOV        DR8,@-R7
        FMOV        DR6,@-R7
        DT          R3
        FMOV        DR2,@-R7
        FMOV        DR0,@-R7
        PREF        @R7
        FSCHG
        BF/S        ?strip
        ADD         #32,R7
        COUNT_STRIPS
        MOV.L       @R15+,R9
        RTS
        MOV.L       @R15+,R10
        STRIP_CONSTANTS
}
/* clang-format on */
