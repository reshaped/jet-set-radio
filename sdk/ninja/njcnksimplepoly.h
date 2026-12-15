#ifndef NJCNKSIMPLEPOLY_H
#define NJCNKSIMPLEPOLY_H

#include <ninja.h>

#include "ninja/njcnksimplebuf.h"

/* the steps of njCnkSimplePolygon and its Clip, Db and DbClip variants. R4 to
 * R7 hold a routine's arguments, and FR4 the ambient. R4 walks the strips, and
 * R7 the store queue. OPEN_POLYGONS saves _nj_control_3d_flag_ on the stack. it
 * leaves R1 counting the strips, and R6 the Sint16s of user data after each
 * triangle's last vertex. the routine then clears R3 and doubles R6 to bytes.
 * R2 counts the vertices sent and R3 those read, which FINISH_POLYGONS adds
 * to _nj_draw_polygon_ and _nj_calc_polygon_ */
/* clang-format off */
#pragma asm
        .IMPORT     __nj_control_3d_flag_
        .IMPORT     __nj_calc_polygon_
        .IMPORT     __nj_draw_polygon_

        .MACRO      OPEN_POLYGONS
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
        MOV.L       ?count_mask,R0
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
        .ENDM

; START_STRIP reads a strip's vertex count into R8, and the address of its
; first vertex into R9. sign holds the winding: 1, or -1 under
; NJD_CONTROL_3D_MIRROR_MODEL, and a negative count negates it. the routine
; keeps the triangle a, b, c in R9, R10 and R11
        .MACRO      START_STRIP sign
?strip:
        MOV         #5,R0
        MOV.W       @R4+,R8
        MOV.W       @R4+,R9
        SHLD        R0,R9
        MOV.L       @R15,R0
        SHLL        R0
        FLDI1       \sign
        BF          ?winding
        FNEG        \sign
?winding:
        ADD         R5,R9
        CMP/PZ      R8
        PREF        @R9
        BT          ?length_ready
        NEG         R8,R8
        FNEG        \sign
?length_ready:
        .ENDM

        .MACRO      FINISH_POLYGONS
?next_strip:
        DT          R1
        BT          ?finish
        BRA         ?strip
        NOP
?finish:
        FSCHG
        MOV.L       ?draw_count,R4
        MOV         R7,R0
        MOV.L       ?calc_count,R5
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

        .MACRO      POLYGON_CONSTANTS
        .ALIGN      4
?count_mask:
        .DATA.L     H'3FFF
?vertex:
        .DATA.L     H'E0000000
?end_vertex:
        .DATA.L     H'F0000000
?draw_count:
        .DATA.L     __nj_draw_polygon_
?calc_count:
        .DATA.L     __nj_calc_polygon_
        .ENDM

; SAVE_STRIP turns SZ to the 0 that SHC's calling interface wants. it pushes
; R1 to R6, FR4 and sign, and loads the routine's ?clipper into R0.
; CLIP_TRIANGLE calls that on R9, R10 and R11. the clipper takes the queue
; address in R7, the ambient in FR4 and the winding in FR5. CLIP_TRIANGLE
; puts its result in R7 and pops the rest. the caller turns SZ back
        .MACRO      SAVE_STRIP sign
        FSCHG
        MOV.L       R1,@-R15
        MOV.L       R2,@-R15
        MOV.L       R3,@-R15
        MOV.L       R4,@-R15
        MOV.L       R5,@-R15
        MOV.L       R6,@-R15
        FMOV.S      FR4,@-R15
        FMOV.S      \sign,@-R15
        MOV.L       ?clipper,R0
        .ENDM

        .MACRO      CLIP_TRIANGLE sign
        MOV         R9,R4
        MOV         R10,R5
        JSR         @R0
        MOV         R11,R6
        MOV         R0,R7
        FMOV.S      @R15+,\sign
        FMOV.S      @R15+,FR4
        MOV.L       @R15+,R6
        MOV.L       @R15+,R5
        MOV.L       @R15+,R4
        MOV.L       @R15+,R3
        MOV.L       @R15+,R2
        MOV.L       @R15+,R1
        .ENDM
#pragma endasm
/* clang-format on */

#endif
