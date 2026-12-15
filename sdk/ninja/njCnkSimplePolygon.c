#include "ninja/njcnksinglepoly.h"

/* draw each triangle whose screen area, signed by the strip's winding, is
 * below 0. consecutive drawn triangles go out as one strip, whose last vertex
 * carries the end-of-strip command */
/* clang-format off */
#pragma inline_asm(njCnkSimplePolygon)
Uint32 *njCnkSimplePolygon(Sint16 *list, NJS_CNK_SIMPLE_BUF *vertices,
                           Uint32 strips, Uint32 *sq, Float ambient)
{
        SINGLE_SIDED
        STRIP_TRIANGLE
        FMOV        @R11+,DR10
        FSUB        FR7,FR11
        FMOV        @R11+,DR12
        FSUB        FR1,FR7
        ADD         #-16,R11
        FSUB        FR8,FR12
        FSUB        FR2,FR8
        ADD         #-16,R10
        FMUL        FR12,FR7
        FMUL        FR11,FR8
        FLDI0       FR6
        FSUB        FR8,FR7
        FMUL        FR5,FR7
        FCMP/GT     FR7,FR6
        FNEG        FR5
        BF/S        ?culled
        TST         R12,R12
        VISIBLE_TRIANGLE
        END_RUN
        NEXT_TRIANGLE
        POLYGON_CONSTANTS
?control:
        .DATA.L     __nj_control_3d_flag_
}
/* clang-format on */
