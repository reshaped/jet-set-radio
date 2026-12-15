#ifndef NJCNKFULL_H
#define NJCNKFULL_H

#include "ninja/njcnkmodel.h"
#include "ninja/njcnkvertex.h"
#include "ninja/njcnkbuf.h"

/* the steps of the njCnkVertex routines. each writes a vertex chunk's vertices
 * as NJS_CNK_VERTEX_BUF records, through the store queue at R2. a record's two
 * halves go out as one queue's 32 bytes each. FR0 holds a vertex's 1 / z. R0
 * counts the vertices nearer than z = 1, whose clip is set. the routine returns
 * that count. STORE_VERTEX's kind is the vertex's vtype */
/* clang-format off */
#pragma asm
        .MACRO      SAVE_SCALES
        FMOV.S      FR15,@-R15
        FMOV.S      FR14,@-R15
        FMOV.S      FR13,@-R15
        FMOV.S      FR12,@-R15
        .ENDM

        .MACRO      FULL_STREAM stride,cache
        MOV.L       @R4+,R1
        MOV.L       @R4+,R3
        MOV.L       @R4+,\cache
        PREF        @R3
        MOV.L       @R4+,R2
        MOV         R3,R5
        ADD         #\stride,R5
        SCREEN_SCALES FR12,FR13,FR14,FR15
        .ENDM

        .MACRO      FULL_BEGIN
        PREF        @R5
        MOV         #0,R6
        MOV         #0,R0
        .ENDM

; with no normal, a vertex keeps its position before the transform in v
        .MACRO      COPY_POSITION
        FMOV.S      @R3+,FR4
        FMOV.S      @R3+,FR5
        FMOV.S      @R3+,FR6
        FLDI1       FR7
        FMOV        FR4,FR8
        FMOV        FR5,FR9
        FMOV        FR6,FR10
        FTRV        XMTRX,FV4
        .ENDM

        .MACRO      FULL_DEPTH stride
        FLDI1       FR0
        ADD         #\stride,R5
        FDIV        FR6,FR0
        PREF        @R5
        .ENDM

        .MACRO      CLEAR_ATTRIBUTES
        MOV         #0,R6
        ADD         #64,R2
        MOV.L       R6,@-R2
        MOV.L       R6,@-R2
        MOV.L       R6,@-R2
        MOV.L       R6,@-R2
        .ENDM

        .MACRO      NINJA_FLAG
        MOV         #0,R6
        ADD         #64,R2
        MOV.L       R6,@-R2
        MOV.L       @R3+,R6
        MOV.L       R6,@-R2
        MOV         #0,R6
        MOV.L       R6,@-R2
        MOV.L       R6,@-R2
        .ENDM

        .MACRO      USER_FLAG
        ADD         #64,R2
        MOV.L       R6,@-R2
        MOV         #0,R6
        MOV.L       R6,@-R2
        MOV.L       R6,@-R2
        MOV.L       R6,@-R2
        .ENDM

        .MACRO      DIFFUSE_COLOR
        MOV         #0,R6
        ADD         #64,R2
        MOV.L       R6,@-R2
        MOV.L       R6,@-R2
        MOV.L       R6,@-R2
        MOV.L       @R3+,R6
        MOV.L       R6,@-R2
        .ENDM

        .MACRO      STORE_VERTEX kind,temp,cache
        FMOV.S      FR10,@-R2
        FMOV.S      FR9,@-R2
        FMOV.S      FR8,@-R2
        MOV         #\kind,\temp
        MOV.L       \temp,@-R2
        PREF        @R2
        ADD         #-4,R2
        FMOV.S      FR6,@-R2
        FMOV.S      FR5,@-R2
        FMOV.S      FR4,@-R2
        FMOV.S      FR0,@-R2
        FMUL        FR13,FR5
        FMOV        FR15,FR2
        FMUL        FR12,FR4
        FMOV        FR14,FR1
        FMAC        FR0,FR5,FR2
        FMAC        FR0,FR4,FR1
        FMOV.S      FR2,@-R2
        FMOV.S      FR1,@-R2
        FLDI1       FR3
        FCMP/GT     FR6,FR3
        MOVT        R6
        ADD         R6,R0
        MOV.L       R6,@-R2
        OCBI        @\cache
        ADD         #32,\cache
        OCBI        @\cache
        ADD         #32,\cache
        DT          R1
        PREF        @R2
        BF/S        ?vertex
        ADD         #64,R2
        .ENDM

        .MACRO      RESTORE_SCALES
        FMOV.S      @R15+,FR12
        FMOV.S      @R15+,FR13
        FMOV.S      @R15+,FR14
        RTS
        FMOV.S      @R15+,FR15
        .ENDM

; the word at R3 holds a normal as three signed 10-bit fields: x at bit 20,
; y at bit 10 and z at bit 0. each is scaled by the 1/512 in FPUL. FV8 takes
; the normal transformed by XMTRX
        .MACRO      TRANSFORM_PACKED zreg
        MOV.L       @R3+,R4
        FSTS        FPUL,FR11
        MOV         R4,R8
        SHLL2       R4
        MOV         R8,\zreg
        SHLL8       R8
        SHLL2       R8
        MOV         #22,R6
        SHLL2       R8
        SHLD        R6,\zreg
        NEG         R6,R6
        SHAD        R6,R4
        SHAD        R6,R8
        SHAD        R6,\zreg
        LDS         R4,FPUL
        FLOAT       FPUL,FR8
        LDS         R8,FPUL
        FLOAT       FPUL,FR9
        LDS         \zreg,FPUL
        FLOAT       FPUL,FR10
        FMUL        FR11,FR8
        FMUL        FR11,FR9
        FMUL        FR11,FR10
        FLDS        FR11,FPUL
        FLDI0       FR11
        FTRV        XMTRX,FV8
        .ENDM

; clear the two flags. R6 holds two 16-bit colors: the diffuse in its high
; half and the offset color in its low half. this moves the diffuse to R6's
; low half and the offset color to R7
        .MACRO      SPLIT_COLORS
        MOV         #0,R7
        ADD         #64,R2
        MOV.L       R7,@-R2
        MOV.L       R7,@-R2
        EXTU.W      R6,R7
        SHLR16      R6
        .ENDM

        .MACRO      STORE_INTENSITIES
        MOV.L       ?rgb,R9
        SHLR8       R7
        MUL.L       R9,R7
        STS         MACL,R7
        SHLR8       R6
        MUL.L       R9,R6
        MOV.L       ?alpha,R9
        STS         MACL,R6
        OR          R9,R7
        OR          R9,R6
        MOV.L       R7,@-R2
        MOV.L       R6,@-R2
        .ENDM

        .MACRO      STORE_565 src
        MOV         \src,R0
        SHLR8       R0
        SHLR2       R0
        SHLR        R0
        AND         #31,R0
        SHLL2       R0
        SHLL        R0
        ADD         R0,R9
        SHLL8       R9
        MOV         \src,R0
        SHLR2       R0
        SHLR2       R0
        SHLR        R0
        AND         #63,R0
        SHLL2       R0
        ADD         R0,R9
        SHLL8       R9
        MOV         \src,R0
        AND         #31,R0
        SHLL2       R0
        SHLL        R0
        ADD         R0,R9
        MOV.L       R9,@-R2
        .ENDM

        .MACRO      APPEND_DIFFUSE
        AND         #15,R0
        MOV         R0,R10
        SHLL2       R0
        SHLL2       R0
        ADD         R10,R0
        ADD         R0,R9
        .ENDM

        .MACRO      STORE_4444
        MOV         #0,R9
        MOV         R6,R0
        SHLR8       R0
        SHLR2       R0
        SHLR2       R0
        APPEND_DIFFUSE
        SHLL8       R9
        MOV         R6,R0
        SHLR8       R0
        APPEND_DIFFUSE
        SHLL8       R9
        MOV         R6,R0
        SHLR2       R0
        SHLR2       R0
        APPEND_DIFFUSE
        SHLL8       R9
        MOV         R6,R0
        APPEND_DIFFUSE
        MOV.L       R9,@-R2
        .ENDM

#pragma endasm
/* clang-format on */

#endif
