#include "ninja/njcnkvertex.h"

/* transform NJD_CV_VN_SH vertices, each a position and a normal, four floats
 * apiece. it stores what njCnkSimpleVertexVN stores */
/* clang-format off */
#pragma inline_asm(njCnkSimpleVertexSHVN)
Int njCnkSimpleVertexSHVN(CnkVertexParams *params)
{
        SAVE_LIGHT
        SIMPLE_LIGHT 32
?vertex:
        TRANSFORM_XYZW
        FMOV        @R3+,DR8
        FMOV        @R3+,DR10
        FTRV        XMTRX,FV8
        FSCHG
        NORMAL_DEPTH 32
        SIMPLE_SHADE
        RESTORE_LIGHT
}
/* clang-format on */
