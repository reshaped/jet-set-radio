#include "ninja/njcnkvertex.h"

/* transform NJD_CV_UF and NJD_CV_NF vertices, each x, y, z and a flags word.
 * it skips the flags and stores what njCnkSimpleVertexV stores */
/* clang-format off */
#pragma inline_asm(njCnkSimpleVertexV1)
Int njCnkSimpleVertexV1(CnkVertexParams *params)
{
        OPEN_STREAM 16
        SCREEN_SCALES FR0,FR1,FR2,FR3
        FLDI0       FR9
        FLDI1       FR10
        PREF        @R5
        MOV         #0,R6
?vertex:
        TRANSFORM_XYZ
        SIMPLE_RECIPROCAL 16
        ADD         #4,R3
        SIMPLE_POSITION
        FMOV.S      FR10,@-R2
        SIMPLE_STORE
}
/* clang-format on */
