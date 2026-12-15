#include "ninja/njcnksimpletex.h"
#include "ninja/njcnksimpleclip.h"

/* njCnkSimpleTexture with a near plane at z = 1. a triangle with any z below 1
 * isn't drawn whole, and leaves R0 at 1. a back face leaves R0 at 0. either
 * ends the open strip. where R0 is 1 and any z is above 1,
 * njCnkSimpleTextureNearClip clips and sends the triangle */
/* clang-format off */
#pragma inline_asm(njCnkSimpleTextureClip)
Uint32 *njCnkSimpleTextureClip(Sint16 *list, NJS_CNK_SIMPLE_BUF *vertices,
                               Uint32 strips, Uint32 *sq, Float ambient,
                               Float uv_scale)
{
        .IMPORT     _njCnkSimpleTextureNearClip
        START_STRIPS
        MOV.L       ?vertex,R13
        MOV.L       ?last_vertex,R14
        STRIP_HEAD
        STRIP_UV    FR5
        FLDI1       FR3
        FSUB        FR1,FR2
        FMOV.S      @R9,FR1
        FSUB        FR7,FR8
        FMOV.S      @R10,FR7
        PREF        @R4
        FMUL        FR0,FR8
        FMOV.S      @R11,FR0
        ADD         #-20,R4
        FCMP/GT     FR1,FR3
        FSCHG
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
        DRAW_FRONT
        TST         R12,R12
        CLOSE_FRONT
        TST         R0,R0
        BF          ?clip
?next:
        FNEG        FR9
        MOV         R10,R9
        ADD         R6,R4
        DT          R8
        MOV         R11,R10
        BT          ?last
        FMOV        DR12,DR10
        BRA         ?triangle
        FMOV        DR14,DR12
?last:
        LAST_FRONT
        END_STRIPS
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
        FMOV        FR4,FR0
        FMOV        FR9,FR1
        MOV.L       ?near_clip,R0
        MOV         R9,R4
        MOV         R10,R5
        MOV         R11,R6
        CLIP_UV
        JSR         @R0
        FMOV        FR1,FR11
        RESTORE_TRIANGLE
        BRA         ?next
        FSCHG
        STRIP_CONSTANTS
?near_clip:
        .DATA.L     _njCnkSimpleTextureNearClip
?control:
        .DATA.L     __nj_control_3d_flag_
}
/* clang-format on */
