#ifndef NJCNKDOUBLEPOLY_H
#define NJCNKDOUBLEPOLY_H

#include "ninja/njcnksimplepoly.h"

/* a double-sided strip goes out as runs of one facing each. a change of
 * facing ends the open run with the shared vertex. a run of the other facing
 * starts there. R12 counts the vertices of a front-facing run, and R13 those
 * of a back-facing one. a back-facing vertex negates its diffuse and specular
 * intensities */
/* clang-format off */
#pragma asm
        .MACRO      DOUBLE_SIDED
        OPEN_POLYGONS
        FLDI1       FR9
        MOV         #0,R3
        SHLL        R6
        .ENDM

        .MACRO      DOUBLE_TRIANGLE
        FSCHG
        START_STRIP FR9
        ADD         R8,R3
        ADD         #-2,R8
        MOV         #0,R12
        MOV         #0,R13
        MOV         #5,R0
        MOV.W       @R4+,R10
        SHLD        R0,R10
        ADD         R5,R10
        PREF        @R10
?triangle:
        MOV.W       @R4+,R11
        FSCHG
        ADD         #4,R9
        ADD         #4,R10
        FMOV.S      @R9+,FR0
        MOV         #5,R0
        FMOV.S      @R9+,FR6
        SHLD        R0,R11
        FMOV.S      @R10+,FR1
        ADD         R5,R11
        FMOV.S      @R10+,FR7
        PREF        @R11
        ADD         #-12,R9
        FSUB        FR1,FR0
        ADD         #-12,R10
        FSUB        FR7,FR6
        ADD         #4,R11
        FMOV.S      @R11+,FR2
        ADD         #20,R4
        FMOV.S      @R11+,FR8
        FSUB        FR1,FR2
        .ENDM

        .MACRO      LOAD_VERTEX source,amount,counter
        FMOV        @\source+,DR0
        ADD         \amount,\counter
        FMOV        @\source+,DR2
        ADD         #16,R7
        FMOV        @\source+,DR6
        .ENDM

        .MACRO      ADD_AMBIENT lit
        FADD        FR4,FR6
        FMOV        DR2,@-R7
        FCMP/GT     FR6,FR4
        FMOV        DR0,@-R7
        FSCHG
        BF          \lit
        FMOV        FR4,FR6
\lit:
        .ENDM

        .MACRO      EMIT_VERTEX
        MOV.L       ?vertex,R14
        FSCHG
        MOV.L       R14,@R7
        ADD         #24,R7
        FMOV        DR6,@R7
        PREF        @R7
        .ENDM

        .MACRO      SWITCH_FACE count
        MOV.L       ?end_vertex,R14
        ADD         \count,R2
        MOV.L       R14,@R7
        FSCHG
        ADD         #24,R7
        MOV         #0,\count
        FMOV        DR6,@R7
        PREF        @R7
        ADD         #8,R7
        .ENDM

        .MACRO      FRONT_FACING
        TST         R13,R13
        BT          ?front
        LOAD_VERTEX R10,#1,R13
        ADD         #-24,R10
        FNEG        FR6
        ADD_AMBIENT ?close_back
        FNEG        FR7
        SWITCH_FACE R13
?front:
        TST         R12,R12
        BF          ?continue_front
        LOAD_VERTEX R9,#1,R12
        ADD         #-24,R9
        ADD_AMBIENT ?first_front
        EMIT_VERTEX
        ADD         #8,R7
?continue_front:
        LOAD_VERTEX R10,#1,R12
        ADD         #-24,R10
        ADD_AMBIENT ?next_front
        EMIT_VERTEX
        BRA         ?advance
        ADD         #8,R7
        .ENDM

        .MACRO      BACK_FACING
?back:
        TST         R12,R12
        BT          ?begin_back
        LOAD_VERTEX R10,#1,R12
        ADD         #-24,R10
        ADD_AMBIENT ?close_front
        SWITCH_FACE R12
?begin_back:
        TST         R13,R13
        BF          ?continue_back
        LOAD_VERTEX R9,#1,R13
        ADD         #-24,R9
        FNEG        FR6
        ADD_AMBIENT ?first_back
        FNEG        FR7
        EMIT_VERTEX
        ADD         #8,R7
?continue_back:
        LOAD_VERTEX R10,#1,R13
        ADD         #-24,R10
        FNEG        FR6
        ADD_AMBIENT ?next_back
        FNEG        FR7
        EMIT_VERTEX
        .ENDM

; end the open run with the loaded vertex. FINISH_SIDE does so at the last
; vertex before a clipped triangle, and at the third vertex of the strip's
; last triangle
        .MACRO      LAST_VERTEX
        MOV.L       ?end_vertex,R14
        ADD         #1,R2
        MOV.L       R14,@R7
        FSCHG
        ADD         #24,R7
        FMOV        DR6,@R7
        PREF        @R7
        .ENDM

        .MACRO      FINISH_SIDE source,back,front_lit,back_lit,done
        TST         R12,R12
        BT          \back
        LOAD_VERTEX \source,R12,R2
        ADD         #-24,\source
        ADD_AMBIENT \front_lit
        LAST_VERTEX
        BRA         \done
        ADD         #8,R7
\back:
        TST         R13,R13
        BT          \done
        LOAD_VERTEX \source,R13,R2
        FNEG        FR6
        ADD         #-24,\source
        ADD_AMBIENT \back_lit
        FNEG        FR7
        LAST_VERTEX
        ADD         #8,R7
        .ENDM

        .MACRO      NEXT_DOUBLE_TRIANGLE
        DT          R8
        ADD         R6,R4
        BT/S        ?end_strip
        MOV         R10,R9
        BRA         ?triangle
        MOV         R11,R10
?end_strip:
        FINISH_SIDE R11,?last_back,?end_front_lit,?end_back_lit,?next_strip
        FINISH_POLYGONS
        .ENDM
#pragma endasm
/* clang-format on */

#endif
