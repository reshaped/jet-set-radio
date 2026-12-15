#include "ninja/njcnkdoublepoly.h"

/* njCnkSimplePolygonDb with a near plane at z = 1. a triangle with any z below
 * 1 isn't drawn whole, and ends the open strip, front or back. where it also
 * has a z above 1, njCnkSimplePolygonDbNearClip clips and sends it */
/* @bug the depth test at ?reset counts a and b as beyond z = 1 where z > 1, but
 * c where z >= 1. so a triangle with c at exactly z = 1, and a and b no
 * farther, goes to the near clip with no corner beyond z = 1. the near clip
 * then sends four uninitialized corners */
/* clang-format off */
#pragma inline_asm(njCnkSimplePolygonDbClip)
Uint32 *njCnkSimplePolygonDbClip(Sint16 *list, NJS_CNK_SIMPLE_BUF *vertices,
                                 Uint32 strips, Uint32 *sq, Float ambient)
{
        .IMPORT     _njCnkSimplePolygonDbNearClip
        DOUBLE_SIDED
        FLDI1       FR15
        DOUBLE_TRIANGLE
        PREF        @R4
        FSCHG
        ADD         #-20,R4
        ADD         #-12,R11
        FMOV        @R9,DR12
        FSUB        FR7,FR8
        FCMP/GT     FR12,FR15
        FMUL        FR0,FR8
        BT          ?near_plane
        FMOV        @R10,DR12
        FMUL        FR2,FR6
        FCMP/GT     FR12,FR15
        FLDI0       FR7
        BT          ?near_plane
        FMOV        @R11,DR12
        FSUB        FR8,FR6
        FCMP/GT     FR12,FR15
        FMUL        FR9,FR6
        BT          ?near_plane
        FCMP/GT     FR6,FR7
        BF/S        ?back
        NOP
        FRONT_FACING
?near_plane:
        BRA         ?clip
        NOP
        BACK_FACING
        BRA         ?advance
        ADD         #8,R7
?clip:
        FINISH_SIDE R10,?clip_back,?clip_front_lit,?clip_back_lit,?reset
?reset:
        MOV         #0,R12
        FMOV        @R9,DR0
        MOV         #0,R13
        FCMP/GT     FR15,FR0
        FMOV        @R10,DR0
        BT          ?intersect
        FCMP/GT     FR15,FR0
        FMOV        @R11,DR0
        BT          ?intersect
        FCMP/GT     FR0,FR15
        BT          ?advance
?intersect:
        SAVE_STRIP  FR9
        FMOV        FR9,FR5
        CLIP_TRIANGLE FR9
        FSCHG
?advance:
        FNEG        FR9
        NEXT_DOUBLE_TRIANGLE
        POLYGON_CONSTANTS
?clipper:
        .DATA.L     _njCnkSimplePolygonDbNearClip
?control:
        .DATA.L     __nj_control_3d_flag_
}
/* clang-format on */
