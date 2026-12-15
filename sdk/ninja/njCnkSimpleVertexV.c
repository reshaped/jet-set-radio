#include "ninja/njcnkvertex.h"

/* transform NJD_CV vertices, each x, y and z. NJS_CNK_SIMPLE_BUF's inten is
 * 1.0 and spec 0.0, as floats. nx and ny take the transformed position's x and
 * y, before projection */
/* clang-format off */
#pragma inline_asm(njCnkSimpleVertexV)
Int njCnkSimpleVertexV(CnkVertexParams *params)
{
        OPEN_STREAM 12
        SCREEN_SCALES FR0,FR1,FR2,FR3
        FLDI0       FR9
        FLDI1       FR10
        PREF        @R5
        MOV         #0,R6
?vertex:
        TRANSFORM_XYZ
        SIMPLE_RECIPROCAL 12
        SIMPLE_POSITION
        FMOV.S      FR10,@-R2
        SIMPLE_STORE
}
/* clang-format on */
