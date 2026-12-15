#include <ninja.h> /* NOLINT(misc-include-cleaner) */

/* clang-format off */
/* the turn is built in _nj_camera_matrix_, overwriting the view matrix
 * njSetCamera left there */
#pragma inline_asm(njRollCameraInterest)
void njRollCameraInterest(NJS_CAMERA *c, Angle ang)
{
        .IMPORT     __nj_camera_matrix_
        .IMPORT     _njUnitMatrix
        .IMPORT     _njRotate
        .IMPORT     _njCalcVector
        .IMPORT     _njUnitVector
; byte offsets of NJS_CAMERA fields
CAM_VX:         .EQU    12
CAM_VY:         .EQU    16
CAM_VZ:         .EQU    20
CAM_ROLL:       .EQU    24
CAM_LX:         .EQU    40
CAM_LY:         .EQU    52
; an NJS_VECTOR's bytes, and the byte offsets of its y and z
VEC_SIZE:       .EQU    12
VEC_Y:          .EQU    4
VEC_Z:          .EQU    8
        MOV.L       R14,@-R15
        MOV.L       R13,@-R15
        MOV         R4,R14
        MOV.L       R12,@-R15
        MOV         R5,R13
        STS.L       PR,@-R15
        MOV.L       #__nj_camera_matrix_,R12
        ADD         #-VEC_SIZE,R15
        MOV.L       @(CAM_ROLL,R14),R2
        ADD         R5,R2
        MOV.L       #_njUnitMatrix,R3
        MOV         R12,R4
        JSR         @R3
        MOV.L       R2,@(CAM_ROLL,R14)
        MOV         R15,R5
        MOV         #CAM_VZ,R0
        ADD         #VEC_SIZE,R15
        FMOV.S      @(R0,R14),FR3
        FMOV.S      FR3,@-R15
        MOV         #CAM_VY,R0
        FMOV.S      @(R0,R14),FR2
        FMOV.S      FR2,@-R15
        MOV         #CAM_VX,R0
        FMOV.S      @(R0,R14),FR3
        FMOV.S      FR3,@-R15
        MOV.L       #_njRotate,R3
        MOV         R12,R4
        JSR         @R3
        MOV         R13,R6
        MOV         R15,R5
        MOV         R14,R6
        ADD         #CAM_LX,R6
        FMOV.S      @R6+,FR3
        FMOV.S      FR3,@R5
        MOV         #VEC_Y,R0
        FMOV.S      @R6+,FR2
        FMOV.S      FR2,@(R0,R5)
        MOV         #VEC_Z,R0
        FMOV.S      @R6+,FR3
        FMOV.S      FR3,@(R0,R5)
        MOV.L       #_njCalcVector,R3
        MOV         R12,R4
        JSR         @R3
        ADD         #-VEC_SIZE,R6
        MOV.L       #_njUnitVector,R3
        MOV         R14,R4
        JSR         @R3
        ADD         #CAM_LX,R4
        MOV         R15,R5
        MOV         R14,R6
        ADD         #CAM_LY,R6
        FMOV.S      @R6+,FR3
        FMOV.S      FR3,@R5
        MOV         #VEC_Y,R0
        FMOV.S      @R6+,FR2
        FMOV.S      FR2,@(R0,R5)
        MOV         #VEC_Z,R0
        FMOV.S      @R6+,FR3
        FMOV.S      FR3,@(R0,R5)
        MOV.L       #_njCalcVector,R3
        MOV         R12,R4
        JSR         @R3
        ADD         #-VEC_SIZE,R6
        MOV.L       #_njUnitVector,R3
        MOV         R14,R4
        JSR         @R3
        ADD         #CAM_LY,R4
        ADD         #VEC_SIZE,R15
        LDS.L       @R15+,PR
        MOV.L       @R15+,R12
        MOV.L       @R15+,R13
        RTS
        MOV.L       @R15+,R14
}
/* clang-format on */
