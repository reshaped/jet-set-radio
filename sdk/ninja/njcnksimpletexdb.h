#ifndef NJCNKSIMPLETEXDB_H
#define NJCNKSIMPLETEXDB_H

#include "ninja/njcnksimpletex.h"

/* the steps of the double-sided simple textured routines. a double-sided strip
 * goes out as runs of one facing each. a change of facing ends the open run
 * with b. a run of the other facing then starts at a. R12 counts the vertices
 * of a front-facing run, and R13 those of a back-facing one. a back-facing
 * vertex negates its inten and spec. since R13 counts, SEND_VERTEX and
 * CLOSE_SIDE load each vertex's command into R14 */
/* clang-format off */
#pragma asm
        .MACRO      BEGIN_DB
        START_STRIPS
        STRIP_HEAD
        MOV         #0,R13
        STRIP_UV    FR5
        .ENDM

        .MACRO      READ_DB src,count
        FMOV        @\src+,DR0
        ADD         #1,\count
        READ_VERTEX \src,24
        .ENDM

        .MACRO      SHADE_BACK uv,lit
        FNEG        FR6
        SHADE_VERTEX \uv,\lit
        FNEG        FR7
        .ENDM

        .MACRO      CLOSE_SIDE count
        MOV.L       ?last_vertex,R14
        ADD         \count,R2
        MOV.L       R14,@R7
        FSCHG
        ADD         #24,R7
        MOV         #0,\count
        FMOV        DR6,@R7
        PREF        @R7
        ADD         #8,R7
        .ENDM

        .MACRO      SEND_VERTEX
        MOV.L       ?vertex,R14
        FSCHG
        MOV.L       R14,@R7
        ADD         #24,R7
        FMOV        DR6,@R7
        PREF        @R7
        .ENDM

        .MACRO      DRAW_DB_FRONT
        TST         R13,R13
        BT          ?front
        READ_DB     R10,R13
        SHADE_BACK  DR12,?end_back
        CLOSE_SIDE  R13
?front:
        TST         R12,R12
        BF          ?front_b
        READ_DB     R9,R12
        SHADE_VERTEX DR10,?lit_a
        SEND_VERTEX
        ADD         #8,R7
?front_b:
        READ_DB     R10,R12
        SHADE_VERTEX DR12,?lit_b
        SEND_VERTEX
        BRA         ?advance
        ADD         #8,R7
        .ENDM

        .MACRO      DRAW_DB_BACK
?back_face:
        TST         R12,R12
        BT          ?back
        READ_DB     R10,R12
        SHADE_VERTEX DR12,?end_front
        CLOSE_SIDE  R12
?back:
        TST         R13,R13
        BF          ?back_b
        READ_DB     R9,R13
        SHADE_BACK  DR10,?back_lit_a
        SEND_VERTEX
        ADD         #8,R7
?back_b:
        READ_DB     R10,R13
        SHADE_BACK  DR12,?back_lit_b
        SEND_VERTEX
        .ENDM

        .MACRO      SEND_LAST
        MOV.L       ?last_vertex,R14
        ADD         #1,R2
        MOV.L       R14,@R7
        FSCHG
        ADD         #24,R7
        FMOV        DR6,@R7
        PREF        @R7
        .ENDM

; FINISH_DB ends any open run with the vertex at src and its uv, as the
; strip's end. it adds the run to R2, that vertex included, and leaves R12
; and R13 as they were. a routine finishes at b before a clipped triangle,
; and at c at a strip's end
        .MACRO      FINISH_DB src,uv,front_lit,back_path,back_lit,done
        TST         R12,R12
        BT          \back_path
        FMOV        @\src+,DR0
        ADD         R12,R2
        READ_VERTEX \src,24
        SHADE_VERTEX \uv,\front_lit
        SEND_LAST
        BRA         \done
        ADD         #8,R7
\back_path:
        TST         R13,R13
        BT          \done
        FMOV        @\src+,DR0
        ADD         R13,R2
        FMOV        @\src+,DR2
        ADD         #24,R7
        FMOV        @\src+,DR6
        FNEG        FR6
        ADD         #-24,\src
        SHADE_VERTEX \uv,\back_lit
        FNEG        FR7
        SEND_LAST
        ADD         #8,R7
\done:
        .ENDM

        .MACRO      END_DB
        MOV         R10,R9
        DT          R8
        FMOV        DR12,DR10
        BT/S        ?finish
        FMOV        DR14,DR12
        BRA         ?triangle
        MOV         R11,R10
?finish:
        FINISH_DB   R11,DR14,?lit_c,?last_back,?back_lit_c,?end_strip
        END_STRIPS
        STRIP_CONSTANTS
        .ENDM
#pragma endasm
/* clang-format on */
#endif
