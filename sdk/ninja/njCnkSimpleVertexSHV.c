#include "ninja/njcnkvertex.h"

/* transform NJD_CV_SH vertices, each x, y, z and w. it stores what
 * njCnkSimpleVertexV stores */
/* clang-format off */
#pragma inline_asm(njCnkSimpleVertexSHV)
Int njCnkSimpleVertexSHV(CnkVertexParams *params)
{
        OPEN_STREAM 16
        SCREEN_SCALES FR0,FR1,FR2,FR3
        FLDI0       FR9
        FLDI1       FR10
        PREF        @R5
        MOV         #0,R6
?vertex:
        TRANSFORM_XYZW
        FSCHG
        SIMPLE_RECIPROCAL 16
        SIMPLE_POSITION
        FMOV.S      FR10,@-R2
        SIMPLE_STORE
}
/* clang-format on */
