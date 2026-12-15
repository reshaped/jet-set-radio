#include "ninja/njcnksimpletexdb.h"
#include "ninja/njcnksimpleclip.h"

/* njCnkSimpleTextureDb with a near plane at z = 1. a triangle with any z below
 * 1 isn't drawn whole, and ends the open strip, front or back. where it also
 * has a z above 1, njCnkSimpleTextureDbNearClip clips and sends it */
/* @bug the depth test at ?test_z counts a and b as beyond z = 1 where z > 1,
 * but c where z >= 1. so a triangle with c at exactly z = 1, and a and b no
 * farther, goes to the near clip with no corner beyond z = 1. the near clip
 * then sends four uninitialized corners */
/* clang-format off */
#pragma inline_asm(njCnkSimpleTextureDbClip)
Uint32 *njCnkSimpleTextureDbClip(Sint16 *list, NJS_CNK_SIMPLE_BUF *vertices,
                                 Uint32 strips, Uint32 *sq, Float ambient,
                                 Float uv_scale)
{
        .IMPORT     _njCnkSimpleTextureDbNearClip
        BEGIN_DB
        PREF        @R4
        FSUB        FR1,FR2
        ADD         #-20,R4
        FMOV.S      @R9,FR1
        FSUB        FR7,FR8
        FLDI1       FR3
        FMUL        FR0,FR8
        FCMP/GT     FR1,FR3
        FMUL        FR2,FR6
        BT/S        ?clip
        FSCHG
        FMOV.S      @R10,FR0
        FSUB        FR8,FR6
        FCMP/GT     FR0,FR3
        FLDI0       FR7
        BT          ?clip
        FMOV.S      @R11,FR0
        FMUL        FR9,FR6
        FCMP/GT     FR0,FR3
        BT          ?clip
        FCMP/GT     FR6,FR7
        BF/S        ?back_face
        NOP
        DRAW_DB_FRONT
?clip:
        BRA         ?flush
        NOP
        DRAW_DB_BACK
        BRA         ?advance
        ADD         #8,R7
?flush:
        FINISH_DB   R10,DR12,?clip_front,?clip_back,?clip_lit,?test_z
        MOV         #0,R12
        FMOV.S      @R9,FR0
        MOV         #0,R13
        FLDI1       FR3
        FCMP/GT     FR3,FR0
        FMOV.S      @R10,FR0
        BT          ?visible
        FCMP/GT     FR3,FR0
        FMOV.S      @R11,FR0
        BT          ?visible
        FCMP/GT     FR0,FR3
        BT          ?advance
?visible:
        SAVE_TRIANGLE
        MOV.L       ?near_clip,R0
        FMOV        FR4,FR0
        FMOV        FR9,FR1
        CLIP_UV
        FMOV        FR1,FR11
        MOV         R9,R4
        MOV         R10,R5
        JSR         @R0
        MOV         R11,R6
        RESTORE_TRIANGLE
        FSCHG
?advance:
        ADD         R6,R4
        FNEG        FR9
        END_DB
?near_clip:
        .DATA.L     _njCnkSimpleTextureDbNearClip
?control:
        .DATA.L     __nj_control_3d_flag_
}
/* clang-format on */
