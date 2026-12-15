#include "ninja/njcnksimpletexdb.h"

/* clang-format off */
#pragma inline_asm(njCnkSimpleTextureDb)
Uint32 *njCnkSimpleTextureDb(Sint16 *list, NJS_CNK_SIMPLE_BUF *vertices,
                             Uint32 strips, Uint32 *sq, Float ambient,
                             Float uv_scale)
{
        BEGIN_DB
        FACE_AREA
        FCMP/GT     FR6,FR7
        FNEG        FR9
        BF/S        ?back_face
        FSCHG
        DRAW_DB_FRONT
        DRAW_DB_BACK
        ADD         #8,R7
?advance:
        ADD         R6,R4
        END_DB
?control:
        .DATA.L     __nj_control_3d_flag_
}
/* clang-format on */
