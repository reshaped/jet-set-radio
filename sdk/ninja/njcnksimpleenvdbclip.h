#ifndef NJCNKSIMPLEENVDBCLIP_H
#define NJCNKSIMPLEENVDBCLIP_H
#include "ninja/njcnksimpleenvdb.h"
#include "ninja/njcnksimpleenvclip.h"

Uint32 *njCnkSimpleTextureEnvDbNearClip(NJS_CNK_SIMPLE_BUF *,
                                        NJS_CNK_SIMPLE_BUF *,
                                        NJS_CNK_SIMPLE_BUF *, Uint32 *, Float,
                                        Float);

/* the near clip steps of the double-sided environment-mapped routines.
 * ENV_DB_CLIP_AREA goes to ?back_face for a back face. it goes to ?clip for a
 * triangle with a vertex nearer than z = 1. ENV_DB_FLUSH ends the open run at
 * b. it then calls the near clip if a vertex lies beyond z = 1. the clip takes
 * the winding in FR5. ENV_DB_ADVANCE moves on to the next triangle, or at the
 * strip's end ends the open run at c */
/* @bug ENV_DB_FLUSH's depth test, at ?test_z, counts a and b as beyond z = 1
 * where z > 1, but c where z >= 1. so a triangle with c at exactly z = 1, and
 * a and b no farther, goes to the near clip with no corner beyond z = 1. the
 * near clip then sends four uninitialized corners */
/* clang-format off */
#pragma asm
        .MACRO      ENV_DB_CLIP_AREA
        ENV_DB_TRIANGLE
        ADVANCE_PREFETCH
        FMOV.S      @R11+,FR8
        PREF        @R4
        FSUB        FR1,FR2
        ADD         #-16,R4
        FSCHG
        ADD         #12,R11
        FMOV        @R11,DR14
        ADD         #-24,R11
        FSUB        FR7,FR8
        FLDI1       FR3
        FMUL        FR0,FR8
        FMOV.S      @R9,FR0
        FMUL        FR2,FR6
        FCMP/GT     FR0,FR3
        FMOV.S      @R10,FR0
        BT          ?clip
        FCMP/GT     FR0,FR3
        FMOV.S      @R11,FR0
        BT          ?clip
        FCMP/GT     FR0,FR3
        FSUB        FR8,FR6
        FLDI0       FR7
        FMUL        FR9,FR6
        BT          ?clip
        FCMP/GT     FR6,FR7
        BF/S        ?back_face
        NOP
        .ENDM

        .MACRO      ENV_DB_FLUSH
?flush:
        TST         R13,R13
        BT          ?clip_front
        READ_DB     R10,R13
        SHADE_BACK  DR12,?end_clip_back
        MOV.L       ?last_vertex,R14
        ADD         R13,R2
        MOV.L       R14,@R7
        FSCHG
        ADD         #24,R7
        MOV         #0,R13
        FMOV        DR6,@R7
        PREF        @R7
        BRA         ?test_z
        ADD         #8,R7
?clip_front:
        TST         R12,R12
        BT          ?test_z
        READ_DB     R10,R12
        SHADE_VERTEX DR12,?end_clip_front
        CLOSE_SIDE  R12
?test_z:
        FMOV.S      @R9,FR0
        FLDI1       FR2
        FCMP/GT     FR2,FR0
        FMOV.S      @R10,FR0
        BT          ?visible
        FCMP/GT     FR2,FR0
        FMOV.S      @R11,FR0
        BT          ?visible
        FCMP/GT     FR0,FR2
        BT          ?advance
?visible:
        SAVE_TRIANGLE
        MOV.L       ?near_clip,R0
        FMOV        FR9,FR5
        MOV         R9,R4
        MOV         R10,R5
        JSR         @R0
        MOV         R11,R6
        RESTORE_TRIANGLE
        FSCHG
        .ENDM

        .MACRO      ENV_DB_ADVANCE
?advance:
        FMUL        FR5,FR14
        ADD         R6,R4
        FMUL        FR5,FR15
        MOV         R10,R9
        FADD        FR5,FR14
        DT          R8
        FADD        FR5,FR15
        FMOV        DR12,DR10
        FNEG        FR9
        BT/S        ?finish
        FMOV        DR14,DR12
        BRA         ?triangle
        MOV         R11,R10
?finish:
        FINISH_DB   R11,DR14,?lit_c,?last_back,?back_lit_c,?end_strip
        .ENDM
#pragma endasm
/* clang-format on */
#endif
