#ifndef NJCNKVERTEX_H
#define NJCNKVERTEX_H

#include "ninja/njcnkparams.h"

/* the vertex routines' registers. OPEN_STREAM and OPEN_LIT_STREAM load them
 * from the CnkVertexParams at R4, whose five light words OPEN_STREAM skips. R1
 * counts the vertices left. R3 reads the source, and R5 prefetches it one
 * stride ahead. R2 writes the destination through a store queue, and R7
 * invalidates the destination's cache blocks.
 *
 * the near plane is where z is 1. in the macros below, R6 counts the vertices
 * at the plane or nearer. njcnkfull.h's routines mark a vertex as clipped
 * only when it is nearer */
/* clang-format off */
#pragma asm
        .MACRO      OPEN_STREAM stride
        ADD         #20,R4
        MOV.L       @R4+,R1
        MOV.L       @R4+,R3
        MOV.L       @R4+,R7
        PREF        @R3
        MOV.L       @R4+,R2
        MOV         R3,R5
        ADD         #\stride,R5
        .ENDM

        .MACRO      SCREEN_SCALES scale_x,scale_y,cx,cy
        FMOV.S      @R4+,\scale_x
        FMOV.S      @R4+,\scale_y
        FMOV.S      @R4+,\cx
        FMOV.S      @R4+,\cy
        .ENDM

        .MACRO      TRANSFORM_XYZ
        FMOV.S      @R3+,FR4
        FMOV.S      @R3+,FR5
        FMOV.S      @R3+,FR6
        FLDI1       FR7
        FTRV        XMTRX,FV4
        .ENDM

        .MACRO      TRANSFORM_XYZW
        FSCHG
        FMOV        @R3+,DR4
        FMOV        @R3+,DR6
        FTRV        XMTRX,FV4
        .ENDM

; Easy vertices are 16 bytes each. Flush every second vertex and handle
; an odd count at the end. The last word holds intensity or packed color.
        .MACRO      EASY_BEGIN
        PREF        @R5
        MOV         #0,R0
        MOV         #0,R6
        .ENDM

        .MACRO      EASY_RECIPROCAL stride
        FLDI1       FR8
        ADD         #\stride,R5
        FDIV        FR6,FR8
        ADD         #16,R2
        PREF        @R5
        .ENDM

        .MACRO      EASY_STORE intensity
        FMOV.S      \intensity,@-R2
        FCMP/GT     FR11,FR6
        BT          ?screen
        ADD         #1,R6
?screen:
        FMUL        FR1,FR5
        FMUL        FR0,FR4
        FMUL        FR8,FR5
        FMOV.S      FR8,@-R2
        FMUL        FR8,FR4
        FADD        FR3,FR5
        ADD         #1,R0
        FMOV.S      FR5,@-R2
        TST         #1,R0
        FADD        FR2,FR4
        BF/S        ?next
        FMOV.S      FR4,@-R2
        OCBI        @R7
        ADD         #32,R7
        PREF        @R2
?next:
        DT          R1
        BF/S        ?vertex
        ADD         #16,R2
        TST         #1,R0
        BT          ?done
        OCBI        @R7
        PREF        @R2
?done:
        RTS
        MOV         R6,R0
        .ENDM

; Simple vertices occupy a whole queue. Keep the transformed position
; as well as its projection for clipping.
        .MACRO      SIMPLE_RECIPROCAL stride
        ADD         #32,R2
        FLDI1       FR8
        ADD         #\stride,R5
        PREF        @R5
        FDIV        FR6,FR8
        .ENDM

        .MACRO      SIMPLE_POSITION
        FMOV.S      FR5,@-R2
        FMUL        FR1,FR5
        FMOV.S      FR4,@-R2
        FMUL        FR0,FR4
        FMOV.S      FR9,@-R2
        FCMP/GT     FR10,FR6
        .ENDM

        .MACRO      SIMPLE_STORE
        BT          ?screen
        ADD         #1,R6
?screen:
        FMUL        FR8,FR5
        FMOV.S      FR8,@-R2
        FMUL        FR8,FR4
        OCBI        @R7
        FADD        FR3,FR5
        FMOV.S      FR5,@-R2
        FADD        FR2,FR4
        FMOV.S      FR4,@-R2
        ADD         #32,R7
        DT          R1
        FMOV.S      FR6,@-R2
        PREF        @R2
        BF/S        ?vertex
        ADD         #32,R2
        RTS
        MOV         R6,R0
        .ENDM

; Keep the light in FV12. Easy mode takes the dot product in object
; space, using the first three columns of XMTRX to transform the light.
        .MACRO      SAVE_LIGHT
        FMOV.S      FR15,@-R15
        FMOV.S      FR14,@-R15
        FMOV.S      FR13,@-R15
        FMOV.S      FR12,@-R15
        FMOV.S      @R4+,FR12
        FMOV.S      @R4+,FR13
        FMOV.S      @R4+,FR14
        FLDI0       FR15
        .ENDM

        .MACRO      OBJECT_LIGHT
        FSCHG
        FMOV        XD0,DR0
        FMOV        XD2,DR2
        FIPR        FV12,FV0
        FMOV        XD4,DR4
        FMOV        XD6,DR6
        FIPR        FV12,FV4
        FMOV        XD8,DR8
        FMOV        XD10,DR10
        FIPR        FV12,FV8
        FSCHG
        FMOV        FR3,FR12
        FMOV        FR7,FR13
        FMOV        FR11,FR14
        .ENDM

        .MACRO      OPEN_LIT_STREAM stride
        MOV.L       @R4+,R1
        FMUL        FR0,FR12
        MOV.L       @R4+,R3
        FMUL        FR0,FR13
        MOV.L       @R4+,R7
        PREF        @R3
        MOV.L       @R4+,R2
        MOV         R3,R5
        FMUL        FR0,FR14
        ADD         #\stride,R5
        .ENDM

        .MACRO      RESTORE_LIGHT
        FMOV.S      @R15+,FR12
        FMOV.S      @R15+,FR13
        FMOV.S      @R15+,FR14
        FMOV.S      @R15+,FR15
        RTS
        MOV         R6,R0
        .ENDM

; Clamp the dot product to ambient, then store intensity and 1/Z.
        .MACRO      EASY_SHADE
        FCMP/GT     FR15,FR11
        ADD         #16,R2
        BT          ?lit
        FMOV        FR15,FR11
?lit:
        FMOV.S      FR11,@-R2
        FLDI1       FR11
        FCMP/GT     FR11,FR6
        BT          ?screen
        ADD         #1,R6
?screen:
        FMUL        FR1,FR5
        FMUL        FR0,FR4
        FMUL        FR7,FR5
        FMOV.S      FR7,@-R2
        FMUL        FR7,FR4
        FADD        FR3,FR5
        ADD         #1,R0
        FMOV.S      FR5,@-R2
        TST         #1,R0
        FADD        FR2,FR4
        BF/S        ?next
        FMOV.S      FR4,@-R2
        OCBI        @R7
        ADD         #32,R7
        PREF        @R2
?next:
        DT          R1
        BF/S        ?vertex
        ADD         #16,R2
        TST         #1,R0
        BT          ?done
        OCBI        @R7
        PREF        @R2
?done:
        .ENDM

; FR1 holds the packed diffuse word and FR0 the reciprocal depth.
; FMAC projects X and Y into DR2. Write the two pairs back-to-front.
        .MACRO      EASY_PACK
        FMOV        FR10,FR2
        FMUL        FR8,FR4
        FMOV        FR11,FR3
        FMUL        FR9,FR5
        FSCHG
        FMAC        FR0,FR4,FR2
        ADD         #1,R0
        FMAC        FR0,FR5,FR3
        TST         #1,R0
        FMOV        DR0,@-R2
        BF/S        ?next
        FMOV        DR2,@-R2
        OCBI        @R7
        ADD         #32,R7
        PREF        @R2
?next:
        DT          R1
        FSCHG
        BF/S        ?vertex
        ADD         #16,R2
        TST         #1,R0
        BT          ?done
        OCBI        @R7
        PREF        @R2
?done:
        .ENDM

; Packed normals use three signed ten-bit components. Keep the scale
; 1/512 in FPUL across iterations, using FR11 while converting the fields.
        .MACRO      SAVE_PACKED_LIGHT
        FMOV.S      FR15,@-R15
        FMOV.S      FR14,@-R15
        FMOV.S      FR13,@-R15
        FMOV.S      FR12,@-R15
        MOV.L       R10,@-R15
        MOV.L       R9,@-R15
        MOV.L       R8,@-R15
        FMOV.S      @R4+,FR12
        FMOV.S      @R4+,FR13
        FMOV.S      @R4+,FR14
        FLDI0       FR15
        .ENDM

        .MACRO      UNPACK_NORMAL
        MOV.L       @R3+,R4
        FSTS        FPUL,FR11
        MOV         R4,R8
        SHLL2       R4
        MOV         R8,R9
        SHLL8       R8
        SHLL2       R8
        MOV         #22,R10
        SHLL2       R8
        SHLD        R10,R9
        FLDI1       FR7
        FDIV        FR6,FR7
        NEG         R10,R10
        SHAD        R10,R4
        SHAD        R10,R8
        SHAD        R10,R9
        LDS         R4,FPUL
        FLOAT       FPUL,FR8
        LDS         R8,FPUL
        FLOAT       FPUL,FR9
        LDS         R9,FPUL
        FLOAT       FPUL,FR10
        FMUL        FR11,FR8
        FMUL        FR11,FR9
        FMUL        FR11,FR10
        FLDS        FR11,FPUL
        .ENDM

        .MACRO      RESTORE_PACKED_REGS
        MOV.L       @R15+,R8
        MOV.L       @R15+,R9
        MOV.L       @R15+,R10
        .ENDM

        .MACRO      SIMPLE_LIGHT stride
        FMOV.S      @R4+,FR0
        ADD         #4,R4
        OPEN_LIT_STREAM \stride
        SCREEN_SCALES FR0,FR1,FR2,FR3
        PREF        @R5
        MOV         #0,R6
        .ENDM

        .MACRO      NORMAL_XYZ
        FMOV.S      @R3+,FR8
        FMOV.S      @R3+,FR9
        FMOV.S      @R3+,FR10
        FLDI0       FR11
        FTRV        XMTRX,FV8
        .ENDM

        .MACRO      NORMAL_DEPTH stride
        FLDI1       FR7
        ADD         #\stride,R5
        FDIV        FR6,FR7
        PREF        @R5
        .ENDM

; The second light term is the seventeenth power of the dot product.
        .MACRO      SIMPLE_DOT
        FMOV.S      FR6,@R2
        FIPR        FV12,FV8
        ADD         #32,R2
        FMUL        FR1,FR5
        FMOV.S      FR9,@-R2
        FMUL        FR0,FR4
        FMOV.S      FR8,@-R2
        FMUL        FR7,FR5
        FLDI1       FR10
        .ENDM

        .MACRO      SIMPLE_SPECULAR
        BT          ?screen
        ADD         #1,R6
?screen:
        FMOV        FR11,FR10
        FMOV.S      FR7,@-R2
        FADD        FR3,FR5
        FMUL        FR11,FR11
        FADD        FR2,FR4
        FMOV.S      FR5,@-R2
        FMUL        FR11,FR11
        FMOV.S      FR4,@-R2
        FMUL        FR11,FR11
        OCBI        @R7
        .ENDM

        .MACRO      STORE_SPECULAR
        DT          R1
        FMOV.S      FR11,@R2
        PREF        @R2
        BF/S        ?vertex
        ADD         #12,R2
        .ENDM

        .MACRO      SIMPLE_SHADE
        SIMPLE_DOT
        FMUL        FR7,FR4
        ADD         #-4,R2
        FCMP/GT     FR10,FR6
        FMOV.S      FR11,@-R2
        SIMPLE_SPECULAR
        FMUL        FR11,FR11
        ADD         #32,R7
        FMUL        FR10,FR11
        ADD         #16,R2
        STORE_SPECULAR
        .ENDM

; Expand each ARGB4444 nibble to eight bits by multiplying by 17.
        .MACRO      APPEND_NIBBLE
        AND         #15,R0
        MOV         R0,R9
        SHLL2       R0
        SHLL2       R0
        ADD         R9,R0
        ADD         R0,R8
        .ENDM

        .MACRO      COLOR_4444
        MOV.L       @R3+,R4
        SHLR16      R4
        MOV         #0,R8
        MOV         R4,R0
        SHLR8       R0
        SHLR2       R0
        SHLR2       R0
        APPEND_NIBBLE
        SHLL8       R8
        MOV         R4,R0
        SHLR8       R0
        APPEND_NIBBLE
        SHLL8       R8
        MOV         R4,R0
        SHLR2       R0
        SHLR2       R0
        APPEND_NIBBLE
        SHLL8       R8
        MOV         R4,R0
        APPEND_NIBBLE
        MOV         R8,R4
        .ENDM

; Expand RGB565 into R8 with opaque alpha and the low bits zero-filled.
        .MACRO      COLOR_565
        MOV.L       @R3+,R4
        SHLR16      R4
        MOV.L       ?alpha,R8
        MOV         R4,R0
        SHLR8       R0
        SHLR2       R0
        SHLR        R0
        AND         #31,R0
        SHLL2       R0
        SHLL        R0
        ADD         R0,R8
        SHLL8       R8
        MOV         R4,R0
        SHLR2       R0
        SHLR2       R0
        SHLR        R0
        AND         #63,R0
        SHLL2       R0
        ADD         R0,R8
        SHLL8       R8
        MOV         R4,R0
        AND         #31,R0
        SHLL2       R0
        SHLL        R0
        ADD         R0,R8
        .ENDM
#pragma endasm
/* clang-format on */

#endif
