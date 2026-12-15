#ifndef NJCNKSIMPLETEX_H
#define NJCNKSIMPLETEX_H

#include "ninja/njcnksimplebuf.h"

/* the steps of the assembly simple strip routines that send UVs, read or made
 * from normals. R4 to R7 hold a routine's first four arguments, and FR4 onward
 * its Floats. R4 walks the strips, and R7 the store queue. START_STRIPS saves
 * _nj_control_3d_flag_ on the stack. it leaves R1 counting the strips, and R6
 * the bytes of user data after each triangle's last vertex. R2 counts the
 * vertices sent and R3 those read, which END_STRIPS adds to _nj_draw_polygon_
 * and _nj_calc_polygon_. NJCNK_C_STRIPS leaves the imports to SHC, for a file
 * whose C code names the same symbols */
#ifndef NJCNK_C_STRIPS
/* clang-format off */
#pragma asm
        .IMPORT     __nj_control_3d_flag_
        .IMPORT     __nj_draw_polygon_
        .IMPORT     __nj_calc_polygon_
#pragma endasm
/* clang-format on */
#endif
/* clang-format off */
#pragma asm

        .MACRO      START_STRIPS
        MOV.L       R8,@-R15
        MOV.L       R9,@-R15
        MOV.L       R10,@-R15
        MOV.L       R11,@-R15
        MOV.L       R12,@-R15
        MOV.L       R13,@-R15
        MOV.L       R14,@-R15
        FMOV.S      FR12,@-R15
        FMOV.S      FR13,@-R15
        FMOV.S      FR14,@-R15
        FMOV.S      FR15,@-R15
        STS.L       PR,@-R15
        ADD         #-4,R15
        MOV.L       ?control,R0
        MOV.L       @R0,R0
        MOV.L       R0,@R15
        MOV.L       ?strip_mask,R0
        MOV         R4,R2
        ADD         #6,R2
        PREF        @R2
        MOV         R6,R1
        AND         R0,R1
        MOV         #-14,R2
        SHLD        R2,R6
        MOV         #3,R3
        MOV         #0,R2
        AND         R3,R6
        FLDI1       FR9
        MOV         #0,R3
        SHLL        R6
        .ENDM

        .MACRO      END_STRIPS
        DT          R1
        BT          ?done
        BRA         ?strip
        NOP
?done:
        FSCHG
        MOV.L       ?drawn,R4
        MOV         R7,R0
        MOV.L       ?tested,R5
        MOV.L       @R4,R6
        MOV.L       @R5,R7
        ADD         R2,R6
        ADD         R3,R7
        MOV.L       R6,@R4
        MOV.L       R7,@R5
        ADD         #4,R15
        LDS.L       @R15+,PR
        FMOV.S      @R15+,FR15
        FMOV.S      @R15+,FR14
        FMOV.S      @R15+,FR13
        FMOV.S      @R15+,FR12
        MOV.L       @R15+,R14
        MOV.L       @R15+,R13
        MOV.L       @R15+,R12
        MOV.L       @R15+,R11
        MOV.L       @R15+,R10
        MOV.L       @R15+,R9
        RTS
        MOV.L       @R15+,R8
        .ENDM

        .MACRO      STRIP_CONSTANTS
        .ALIGN      4
?strip_mask:
        .DATA.L     H'3FFF
?vertex:
        .DATA.L     H'E0000000
?last_vertex:
        .DATA.L     H'F0000000
?drawn:
        .DATA.L     __nj_draw_polygon_
?tested:
        .DATA.L     __nj_calc_polygon_
        .ENDM

; FR9 holds the winding: 1, or -1 under NJD_CONTROL_3D_MIRROR_MODEL, the
; sign bit of the saved flags. a negative vertex count negates it. R8 counts
; the triangles left in the strip, and R12 the vertices sent of its open run
        .MACRO      STRIP_HEAD
        FSCHG
?strip:
        MOV         #5,R0
        MOV.W       @R4+,R8
        MOV.W       @R4+,R9
        SHLD        R0,R9
        MOV.L       @R15,R0
        SHLL        R0
        FLDI1       FR9
        BF          ?model_winding
        FNEG        FR9
?model_winding:
        ADD         R5,R9
        CMP/PZ      R8
        PREF        @R9
        BT          ?strip_winding
        NEG         R8,R8
        FNEG        FR9
?strip_winding:
        ADD         R8,R3
        ADD         #-2,R8
        MOV         #0,R12
        MOV.W       @R4+,R0
        .ENDM

; R9, R10 and R11 hold the triangle a, b, c. DR10, DR12 and DR14 hold their
; UV pairs, the strip Sint16s times scale. the loop keeps SZ at 1 for paired
; moves. each triangle turns it to 0 for single moves while it takes the area
        .MACRO      STRIP_UV scale
        LDS         R0,FPUL
        MOV.W       @R4+,R0
        FLOAT       FPUL,FR10
        LDS         R0,FPUL
        MOV         #5,R0
        FLOAT       FPUL,FR11
        MOV.W       @R4+,R10
        SHLD        R0,R10
        FMUL        \scale,FR10
        ADD         R5,R10
        FMUL        \scale,FR11
        PREF        @R10
        MOV.W       @R4+,R0
        LDS         R0,FPUL
        MOV.W       @R4+,R0
        FLOAT       FPUL,FR12
        LDS         R0,FPUL
        FLOAT       FPUL,FR13
        FMUL        \scale,FR12
        FMUL        \scale,FR13
?triangle:
        MOV.W       @R4+,R11
        FSCHG
        MOV.W       @R4+,R0
        ADD         #4,R9
        LDS         R0,FPUL
        ADD         #4,R10
        MOV.W       @R4+,R0
        FLOAT       FPUL,FR14
        LDS         R0,FPUL
        MOV         #5,R0
        FMOV.S      @R9+,FR0
        SHLD        R0,R11
        FMOV.S      @R9+,FR6
        FLOAT       FPUL,FR15
        FMOV.S      @R10+,FR1
        ADD         R5,R11
        FMOV.S      @R10+,FR7
        FMUL        \scale,FR14
        PREF        @R11
        FMUL        \scale,FR15
        ADD         #-12,R9
        FSUB        FR1,FR0
        ADD         #-12,R10
        FSUB        FR7,FR6
        ADD         #4,R11
        FMOV.S      @R11+,FR2
        ADD         #20,R4
        FMOV.S      @R11+,FR8
        ADD         #-12,R11
        .ENDM

; FACE_AREA leaves FR6 at twice the signed screen area of a, b, c, times the
; winding. FR6 is negative for a front face. CULL_BACK goes to ?close_front
; for a back face. either way it leaves T set where no run is open, which
; DRAW_FRONT and CLOSE_FRONT test
        .MACRO      FACE_AREA
        FSUB        FR1,FR2
        FSUB        FR7,FR8
        PREF        @R4
        FMUL        FR0,FR8
        FMUL        FR2,FR6
        FLDI0       FR7
        FSUB        FR8,FR6
        ADD         #-20,R4
        FMUL        FR9,FR6
        .ENDM

        .MACRO      CULL_BACK
        FACE_AREA
        FSCHG
        FCMP/GT     FR6,FR7
        FNEG        FR9
        BF/S        ?close_front
        TST         R12,R12
        .ENDM

        .MACRO      NEXT_TRIANGLE
        MOV         R10,R9
        ADD         R6,R4
        MOV         R11,R10
        DT          R8
        FMOV        DR12,DR10
        BF/S        ?triangle
        FMOV        DR14,DR12
        .ENDM

; a vertex loads as three pairs. z and x go into DR0, which the caller
; reads. y and 1 / z go into DR2, and inten and spec into DR6. READ_VERTEX
; reads those two. it advances R7 by bytes and returns src to the vertex.
; the command overwrites z in the first word of the packet
        .MACRO      READ_VERTEX src,bytes
        FMOV        @\src+,DR2
        ADD         #\bytes,R7
        FMOV        @\src+,DR6
        ADD         #-24,\src
        .ENDM

; SHADE_VERTEX stores uv, DR2 and DR0 from R7 down to the first packet word.
; FR6 becomes inten plus the ambient in FR4, never below the ambient.
; it leaves SZ at 0
        .MACRO      SHADE_VERTEX uv,lit
        FMOV        \uv,@-R7
        FADD        FR4,FR6
        FMOV        DR2,@-R7
        FCMP/GT     FR6,FR4
        FMOV        DR0,@-R7
        FSCHG
        BF          \lit
        FMOV        FR4,FR6
\lit:
        .ENDM

        .MACRO      EMIT_FRONT src,uv,lit
        FMOV        @\src+,DR0
        ADD         #1,R12
        READ_VERTEX \src,24
        SHADE_VERTEX \uv,\lit
        FSCHG
        MOV.L       R13,@R7
        ADD         #24,R7
        FMOV        DR6,@R7
        PREF        @R7
        .ENDM

        .MACRO      DRAW_FRONT
        BF          ?second
        EMIT_FRONT  R9,DR10,?lit_a
        ADD         #8,R7
?second:
        EMIT_FRONT  R10,DR12,?lit_b
        BRA         ?advance
        ADD         #8,R7
?close_front:
        .ENDM

        .MACRO      CLOSE_FRONT
        BT          ?advance
        FMOV        @R10+,DR0
        ADD         #1,R12
        READ_VERTEX R10,24
        SHADE_VERTEX DR12,?lit_end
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

        .MACRO      LAST_FRONT
        TST         R12,R12
        BT          ?end_strip
        FMOV        @R11+,DR0
        ADD         R12,R2
        READ_VERTEX R11,24
        SHADE_VERTEX DR14,?lit_last
        ADD         #1,R2
        MOV.L       R14,@R7
        FSCHG
        ADD         #24,R7
        FMOV        DR6,@R7
        PREF        @R7
        ADD         #8,R7
?end_strip:
        .ENDM
#pragma endasm
/* clang-format on */
#endif
