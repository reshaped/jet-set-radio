#ifndef NJCNKEASYCLIP_H
#define NJCNKEASYCLIP_H

#include <kamui.h>
#include <machine.h>
#include "ninja/njcnkeasy.h"

#define NJD_CV_D8 35

extern Int _nj_flat_model_flag_;
extern Int _nj_cnk_easy_vtype_;

/* the parts that njCnkEasyPolygonClip and njCnkEasyTextureClip share. they take
 * their arguments as BEGIN_STRIPS's routines do, and each passes limit as 1. R1
 * counts the vertices drawn, and R2 those tested. R11, R12 and R13 point to a
 * triangle's vertices a, b and c. FR5, FR7 and FR9 hold their 1 / z. R14 counts
 * the open strip's vertices sent so far. CLIP_TRIANGLE jumps to ?outside where
 * a 1 / z is 0 or less, or above limit. CLIP_PARTIAL jumps to ?clip where a
 * 1 / z lies above 0 and below limit. otherwise it goes on to ?advance */
/* clang-format off */
#pragma asm
        .MACRO      CLIP_BEGIN
        .IMPORT     __nj_calc_polygon_
        MOV.L       ?mask,R1
        FMOV.S      FR15,@-R15
        FMOV.S      FR14,@-R15
        FMOV.S      FR13,@-R15
        FMOV.S      FR12,@-R15
        MOV.L       R14,@-R15
        MOV.L       R13,@-R15
        MOV.L       R12,@-R15
        MOV.L       R11,@-R15
        MOV.L       R10,@-R15
        MOV.L       R9,@-R15
        MOV.L       R8,@-R15
        STS.L       PR,@-R15
        MOV         R4,R2
        ADD         #6,R2
        PREF        @R2
        MOV         R6,R3
        AND         R1,R3
        MOV         #-14,R2
        SHLD        R2,R6
        MOV         #3,R2
        AND         R2,R6
        SHLL        R6
        MOV         #0,R1
        MOV         #0,R2
        .ENDM

        .MACRO      CLIP_LENGTH
        PREF        @R11
        CMP/PZ      R10
        BT          ?length
        NEG         R10,R10
?length:
        ADD         R10,R2
        ADD         #-2,R10
        MOV         #0,R14
        .ENDM

        .MACRO      CLIP_TRIANGLE limit
        BF/S        ?outside
        FMOV.S      @(R0,R13),FR9
        FCMP/GT     FR0,FR7
        BF          ?outside
        FCMP/GT     FR0,FR9
        BF          ?outside
        FCMP/GT     \limit,FR5
        BT          ?outside
        FCMP/GT     \limit,FR7
        BT          ?outside
        FCMP/GT     \limit,FR9
        BT          ?outside
        TST         R14,R14
        .ENDM

        .MACRO      CLIP_PARTIAL limit
        FCMP/GT     FR0,FR5
        BF          ?check_b
        FCMP/GT     FR5,\limit
        BT          ?clip
?check_b:
        FCMP/GT     FR0,FR7
        BF          ?check_c
        FCMP/GT     FR7,\limit
        BT          ?clip
?check_c:
        FCMP/GT     FR0,FR9
        BF          ?advance
        FCMP/GT     FR9,\limit
        BT          ?clip
        .ENDM

        .MACRO      CLIP_FINISH
?next:
        DT          R3
        BT          ?done
        BRA         ?strip
        NOP
?done:
        MOV.L       ?drawn,R3
        MOV.L       ?tested,R4
        MOV.L       @R3,R5
        MOV.L       @R4,R6
        ADD         R1,R5
        ADD         R2,R6
        MOV.L       R5,@R3
        MOV.L       R6,@R4
        MOV         R7,R0
        LDS.L       @R15+,PR
        MOV.L       @R15+,R8
        MOV.L       @R15+,R9
        MOV.L       @R15+,R10
        MOV.L       @R15+,R11
        MOV.L       @R15+,R12
        MOV.L       @R15+,R13
        MOV.L       @R15+,R14
        FMOV.S      @R15+,FR12
        FMOV.S      @R15+,FR13
        FMOV.S      @R15+,FR14
        RTS
        FMOV.S      @R15+,FR15
        .ENDM

        .MACRO      PUSH_CLIP_STATE
?clip:
        MOV.L       R6,@-R15
        MOV.L       R5,@-R15
        MOV.L       R4,@-R15
        MOV.L       R3,@-R15
        MOV.L       R2,@-R15
        MOV.L       R1,@-R15
        .ENDM

        .MACRO      CALL_NEAR_CLIP
        MOV         R11,R4
        MOV         R12,R5
        JSR         @R0
        MOV         R13,R6
        .ENDM

        .MACRO      POP_CLIP_STATE
        MOV.L       @R15+,R1
        MOV.L       @R15+,R2
        MOV.L       @R15+,R3
        MOV.L       @R15+,R4
        MOV.L       @R15+,R5
        MOV.L       @R15+,R6
        .ENDM

        .MACRO      CLIP_CONSTANTS nearclip
?mask:
        .DATA.L     H'00003FFF
?normal:
        .DATA.L     H'E0000000
?endflag:
        .DATA.L     H'F0000000
?drawn:
        .DATA.L     __nj_draw_polygon_
?tested:
        .DATA.L     __nj_calc_polygon_
?nearclip:
        .DATA.L     \nearclip
        .ENDM
#pragma endasm
/* clang-format on */

/* blend start and end, the intensity words of two D8 vertices. each holds a
 * packed ARGB color in a Float's bits. result takes each channel t of the way
 * from start's to end's, truncated to a whole value */
#define INTERPOLATE_D8(result, start, end, t)                                  \
    {                                                                          \
        register Float alpha, red, green, blue;                                \
        register Float a0, r0, g0, b0, a1, r1, g1, b1;                         \
        register Uint32 color;                                                 \
        color = *(Uint32 *)&(start);                                           \
        a0 = (color >> 24) & 255;                                              \
        r0 = (color >> 16) & 255;                                              \
        g0 = (color >> 8) & 255;                                               \
        b0 = color & 255;                                                      \
        color = *(Uint32 *)&(end);                                             \
        a1 = (color >> 24) & 255;                                              \
        r1 = (color >> 16) & 255;                                              \
        g1 = (color >> 8) & 255;                                               \
        b1 = color & 255;                                                      \
        alpha = a0 + (a1 - a0) * (t);                                          \
        red = r0 + (r1 - r0) * (t);                                            \
        green = g0 + (g1 - g0) * (t);                                          \
        blue = b0 + (b1 - b0) * (t);                                           \
        color = ((Uint32)alpha << 24) | ((Uint32)red << 16) |                  \
                ((Uint32)green << 8) | (Uint32)blue;                           \
        (result) = color;                                                      \
    }

#endif
