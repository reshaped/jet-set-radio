#include "ninja/njcnkdoublepoly.h"

/* clang-format off */
#pragma inline_asm(njCnkSimplePolygonDb)
Uint32 *njCnkSimplePolygonDb(Sint16 *list, NJS_CNK_SIMPLE_BUF *vertices,
                             Uint32 strips, Uint32 *sq, Float ambient)
{
        DOUBLE_SIDED
        DOUBLE_TRIANGLE
        ADD         #-12,R11
        FSUB        FR7,FR8
        PREF        @R4
        FMUL        FR0,FR8
        FMUL        FR2,FR6
        FLDI0       FR7
        FSUB        FR8,FR6
        ADD         #-20,R4
        FMUL        FR9,FR6
        FCMP/GT     FR6,FR7
        FNEG        FR9
        BF/S        ?back
        FSCHG
        FRONT_FACING
        BACK_FACING
        ADD         #8,R7
?advance:
        NEXT_DOUBLE_TRIANGLE
        POLYGON_CONSTANTS
?control:
        .DATA.L     __nj_control_3d_flag_
}
/* clang-format on */
