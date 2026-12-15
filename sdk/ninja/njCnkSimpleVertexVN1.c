#include "ninja/njcnkvertex.h"

/* transform NJD_CV_VN_UF vertices, each a position, a normal and a flags
 * word. it skips the flags and stores what njCnkSimpleVertexVN stores */
/* clang-format off */
#pragma inline_asm(njCnkSimpleVertexVN1)
Int njCnkSimpleVertexVN1(CnkVertexParams *params)
{
        SAVE_LIGHT
        SIMPLE_LIGHT 28
?vertex:
        TRANSFORM_XYZ
        NORMAL_XYZ
        NORMAL_DEPTH 28
        ADD         #4,R3
        SIMPLE_SHADE
        RESTORE_LIGHT
}
/* clang-format on */
