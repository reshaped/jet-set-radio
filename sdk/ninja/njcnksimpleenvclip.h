#ifndef NJCNKSIMPLEENVCLIP_H
#define NJCNKSIMPLEENVCLIP_H
#include "ninja/njcnksimpleenv.h"
#include "ninja/njcnksimpleclip.h"

Uint32 *njCnkSimpleTextureEnvNearClip(NJS_CNK_SIMPLE_BUF *,
                                      NJS_CNK_SIMPLE_BUF *,
                                      NJS_CNK_SIMPLE_BUF *, Uint32 *, Float,
                                      Float);

/* ADVANCE_PREFETCH moves R4 on to where a clip routine prefetches the strip.
 * the routine then moves R4 back 16 bytes. that leaves it past c's index and
 * any UV pair of c */
#ifdef NJCNK_ENV_TEXTURE
/* clang-format off */
#pragma asm
        .MACRO      ADVANCE_PREFETCH
        ADD         #20,R4
        .ENDM
#pragma endasm
/* clang-format on */
#else
/* clang-format off */
#pragma asm
        .MACRO      ADVANCE_PREFETCH
        ADD         #16,R4
        .ENDM
#pragma endasm
/* clang-format on */
#endif

/* the near clip steps of the single-sided environment-mapped routines.
 * ENV_CLIP_AREA sets R0 to 1 for a triangle with a vertex nearer than z = 1.
 * it sets R0 to 0 for any other. a triangle with R0 set goes to ?close_front,
 * which ends the open run. so does a back face. for a triangle with R0 set,
 * ENV_CLIP_ADVANCE goes on to ENV_CLIP_CALL. ENV_CLIP_CALL calls the near clip
 * with the winding in FR5, where some vertex lies beyond z = 1 */
/* clang-format off */
#pragma asm
        .MACRO      ENV_CLIP_AREA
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
        ADVANCE_PREFETCH
        FMOV.S      @R11+,FR8
        FLDI1       FR3
        ADD         #-12,R11
        FSUB        FR1,FR2
        FMOV.S      @R9,FR1
        FSUB        FR7,FR8
        FMOV.S      @R10,FR7
        PREF        @R4
        FMUL        FR0,FR8
        FMOV.S      @R11,FR0
        ADD         #24,R11
        ADD         #-16,R4
        FCMP/GT     FR1,FR3
        FSCHG
        FMOV        @R11,DR14
        ADD         #-24,R11
        BT/S        ?close_front
        MOV         #1,R0
        FCMP/GT     FR7,FR3
        FMUL        FR2,FR6
        BT          ?close_front
        FLDI0       FR2
        FSUB        FR8,FR6
        FCMP/GT     FR0,FR3
        FMUL        FR9,FR6
        BT          ?close_front
        FCMP/GT     FR6,FR2
        MOV         #0,R0
        BF          ?close_front
        TST         R12,R12
        .ENDM

        .MACRO      ENV_CLIP_ADVANCE
        TST         R0,R0
        BF          ?clip
?next:
        FNEG        FR9
        MOV         R10,R9
        FMUL        FR5,FR14
        ADD         R6,R4
        FMUL        FR5,FR15
        DT          R8
        FADD        FR5,FR14
        MOV         R11,R10
        FADD        FR5,FR15
        BT          ?last
        FMOV        DR12,DR10
        BRA         ?triangle
        FMOV        DR14,DR12
?last:
        .ENDM

        .MACRO      ENV_CLIP_CALL
?clip:
        FMOV.S      @R9,FR0
        FLDI1       FR3
        FCMP/GT     FR3,FR0
        FMOV.S      @R10,FR0
        BT          ?visible
        FCMP/GT     FR3,FR0
        FMOV.S      @R11,FR0
        BT          ?visible
        FCMP/GT     FR3,FR0
        BF          ?next
?visible:
        SAVE_TRIANGLE
        MOV.L       ?near_clip,R0
        MOV         R9,R4
        MOV         R10,R5
        MOV         R11,R6
        JSR         @R0
        FMOV        FR9,FR5
        RESTORE_TRIANGLE
        BRA         ?next
        FSCHG
        .ENDM
#pragma endasm
/* clang-format on */
#endif
