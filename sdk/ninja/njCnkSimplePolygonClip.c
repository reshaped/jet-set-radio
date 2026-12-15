#include "ninja/njcnksinglepoly.h"

/* njCnkSimplePolygon with a near plane at z = 1. a triangle with any z below 1
 * isn't drawn whole, and leaves R0 at 1. a back face leaves R0 at 0. either
 * ends the open strip. where R0 is 1 and any z is above 1,
 * njCnkSimplePolygonNearClip clips and sends the triangle */
/* clang-format off */
#pragma inline_asm(njCnkSimplePolygonClip)
Uint32 *njCnkSimplePolygonClip(Sint16 *list, NJS_CNK_SIMPLE_BUF *vertices,
                               Uint32 strips, Uint32 *sq, Float ambient)
{
        .IMPORT     _njCnkSimplePolygonNearClip
        SINGLE_SIDED
        FLDI1       FR15
        STRIP_TRIANGLE
        ADD         #-16,R10
        MOV         #1,R0
        FMOV        @R11+,DR10
        FCMP/GT     FR0,FR15
        FMOV        @R11+,DR12
        ADD         #-16,R11
        FSUB        FR7,FR11
        BT          ?culled
        FSUB        FR1,FR7
        FCMP/GT     FR6,FR15
        FSUB        FR8,FR12
        BT          ?culled
        FSUB        FR2,FR8
        FCMP/GT     FR10,FR15
        FMUL        FR12,FR7
        BT          ?culled
        FMUL        FR11,FR8
        FLDI0       FR6
        FSUB        FR8,FR7
        FMUL        FR5,FR7
        FCMP/GT     FR7,FR6
        MOV         #0,R0
        BF          ?culled
        TST         R12,R12
        VISIBLE_TRIANGLE
        TST         R12,R12
        END_RUN
        TST         R0,R0
        BF          ?near_plane
?flip:
        FNEG        FR5
        NEXT_TRIANGLE
?near_plane:
        FMOV        @R9,DR0
        FLDI1       FR3
        FCMP/GT     FR3,FR0
        FMOV        @R10,DR0
        BT          ?intersect
        FCMP/GT     FR3,FR0
        FMOV        @R11,DR0
        BT          ?intersect
        FCMP/GT     FR3,FR0
        BF          ?flip
?intersect:
        SAVE_STRIP  FR5
        CLIP_TRIANGLE FR5
        BRA         ?flip
        FSCHG
        POLYGON_CONSTANTS
?clipper:
        .DATA.L     _njCnkSimplePolygonNearClip
?control:
        .DATA.L     __nj_control_3d_flag_
}
/* clang-format on */
