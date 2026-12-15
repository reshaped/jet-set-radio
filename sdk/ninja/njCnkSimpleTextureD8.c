#include "ninja/njcnksimpletex.h"

/* njCnkSimpleTexture for D8 vertices, whose inten and spec words are packed
 * colors. it adds no light, so it takes no ambient. each vertex it sends
 * carries the two words as they are, moved as one pair through DR6 */
/* clang-format off */
#pragma inline_asm(njCnkSimpleTextureD8)
Uint32 *njCnkSimpleTextureD8(Sint16 *list, NJS_CNK_SIMPLE_BUF *vertices,
                             Uint32 strips, Uint32 *sq, Float uv_scale)
{
        .MACRO      EMIT_D8 src,uvpair
        FMOV        @\src+,DR0
        ADD         #1,R12
        READ_VERTEX \src,32
        FMOV        DR6,@-R7
        FMOV        \uvpair,@-R7
        FMOV        DR2,@-R7
        FMOV        DR0,@-R7
        MOV.L       R13,@R7
        PREF        @R7
        .ENDM

        START_STRIPS
        MOV.L       ?vertex,R13
        MOV.L       ?last_vertex,R14
        STRIP_HEAD
        STRIP_UV    FR4
        CULL_BACK
        BF          ?second
        EMIT_D8     R9,DR10
        ADD         #32,R7
?second:
        EMIT_D8     R10,DR12
        BRA         ?advance
        ADD         #32,R7
?close_front:
        BT          ?advance
        FMOV        @R10+,DR0
        ADD         #1,R12
        READ_VERTEX R10,32
        FMOV        DR6,@-R7
        FMOV        DR12,@-R7
        ADD         R12,R2
        FMOV        DR2,@-R7
        MOV         #0,R12
        FMOV        DR0,@-R7
        MOV.L       R14,@R7
        PREF        @R7
        ADD         #32,R7
?advance:
        NEXT_TRIANGLE
        TST         R12,R12
        BT          ?end_strip
        FMOV        @R11+,DR0
        ADD         R12,R2
        READ_VERTEX R11,32
        FMOV        DR6,@-R7
        FMOV        DR14,@-R7
        FMOV        DR2,@-R7
        ADD         #1,R2
        FMOV        DR0,@-R7
        MOV.L       R14,@R7
        PREF        @R7
        ADD         #32,R7
?end_strip:
        END_STRIPS
        STRIP_CONSTANTS
?control:
        .DATA.L     __nj_control_3d_flag_
}
/* clang-format on */
