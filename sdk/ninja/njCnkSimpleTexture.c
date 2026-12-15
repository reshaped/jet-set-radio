#include "ninja/njcnksimpletex.h"

/* clang-format off */
#pragma inline_asm(njCnkSimpleTexture)
Uint32 *njCnkSimpleTexture(Sint16 *list, NJS_CNK_SIMPLE_BUF *vertices,
                           Uint32 strips, Uint32 *sq, Float ambient,
                           Float uv_scale)
{
        START_STRIPS
        MOV.L       ?vertex,R13
        MOV.L       ?last_vertex,R14
        STRIP_HEAD
        STRIP_UV    FR5
        CULL_BACK
        DRAW_FRONT
        CLOSE_FRONT
        NEXT_TRIANGLE
        LAST_FRONT
        END_STRIPS
        STRIP_CONSTANTS
?control:
        .DATA.L     __nj_control_3d_flag_
}
/* clang-format on */
