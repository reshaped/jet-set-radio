#ifndef NJCNKSINGLEPOLY_H
#define NJCNKSINGLEPOLY_H

#include "ninja/njcnksimplepoly.h"

/* the steps of njCnkSimplePolygon and njCnkSimplePolygonClip. R12 counts the
 * vertices sent of the open run. R13 and R14 hold the vertex and end-of-strip
 * commands. a strip's triangles alternate their vertex order, so FR5, the
 * winding, flips with each */
/* clang-format off */
#pragma asm
        .MACRO      SINGLE_SIDED
        OPEN_POLYGONS
        MOV         #0,R3
        SHLL        R6
        MOV.L       ?vertex,R13
        MOV.L       ?end_vertex,R14
        .ENDM

        .MACRO      STRIP_TRIANGLE
        FSCHG
        START_STRIP FR5
        MOV         #5,R0
        MOV.W       @R4+,R10
        SHLD        R0,R10
        ADD         R8,R3
        ADD         R5,R10
        ADD         #-2,R8
        PREF        @R10
        MOV         #0,R12
?triangle:
        FMOV        @R9+,DR0
        MOV         #5,R0
        FMOV        @R9+,DR2
        ADD         #-16,R9
        MOV.W       @R4+,R11
        SHLD        R0,R11
        FMOV        @R10+,DR6
        ADD         R5,R11
        FMOV        @R10+,DR8
        .ENDM

; SHADE_VERTEX reads the vertex at source. it stores its z, x, y and 1 / z
; in words 0 to 3 of the packet at R7. R7 stays at word 0, whose z the
; command then overwrites. FR6 becomes inten plus the ambient in FR4, never
; below the ambient, and FR7 holds spec. SHADE_VERTEX adds amount to counter
; and leaves SZ at 0
        .MACRO      SHADE_VERTEX source,amount,counter,lit
        FMOV        @\source+,DR0
        ADD         \amount,\counter
        FMOV        @\source+,DR2
        ADD         #24,R7
        FMOV        @\source+,DR6
        ADD         #-24,\source
        ADD         #-8,R7
        FADD        FR4,FR6
        FMOV        DR2,@-R7
        FCMP/GT     FR6,FR4
        FMOV        DR0,@-R7
        FSCHG
        BF          \lit
        FMOV        FR4,FR6
\lit:
        .ENDM

        .MACRO      QUEUE_VERTEX
        FSCHG
        MOV.L       R13,@R7
        ADD         #24,R7
        FMOV        DR6,@R7
        PREF        @R7
        .ENDM

        .MACRO      VISIBLE_TRIANGLE
        BF          ?second
        SHADE_VERTEX R9,#1,R12,?lit_first
        QUEUE_VERTEX
        ADD         #8,R7
?second:
        SHADE_VERTEX R10,#1,R12,?lit_second
        QUEUE_VERTEX
        BRA         ?advance
        ADD         #8,R7
?culled:
        .ENDM

        .MACRO      END_RUN
        BT          ?advance
        SHADE_VERTEX R10,#1,R12,?lit_close
        ADD         R12,R2
        MOV.L       R14,@R7
        FSCHG
        ADD         #24,R7
        MOV         #0,R12
        FMOV        DR6,@R7
        PREF        @R7
        ADD         #8,R7
?advance:
        .ENDM

        .MACRO      NEXT_TRIANGLE
        DT          R8
        MOV         R10,R9
        ADD         R6,R4
        BF/S        ?triangle
        MOV         R11,R10
        TST         R12,R12
        BT          ?next_strip
        SHADE_VERTEX R11,R12,R2,?lit_last
        ADD         #1,R2
        MOV.L       R14,@R7
        FSCHG
        ADD         #24,R7
        FMOV        DR6,@R7
        PREF        @R7
        ADD         #8,R7
        FINISH_POLYGONS
        .ENDM
#pragma endasm
/* clang-format on */

#endif
