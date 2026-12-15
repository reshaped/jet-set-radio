#include "ninja/njcnkvertex.h"

/* transform NJD_CV_D8 vertices, each x, y, z and a 32-bit color.
 * NJS_CNK_SIMPLE_BUF's inten takes the color as it is. spec, nx and ny are as
 * njCnkSimpleVertexV leaves them */
/* clang-format off */
#pragma inline_asm(njCnkSimpleVertexVD8)
Int njCnkSimpleVertexVD8(CnkVertexParams *params)
{
        OPEN_STREAM 16
        SCREEN_SCALES FR0,FR1,FR2,FR3
        FLDI1       FR10
        FLDI0       FR9
        PREF        @R5
        MOV         #0,R6
?vertex:
        TRANSFORM_XYZ
        MOV.L       @R3+,R4
        SIMPLE_RECIPROCAL 16
        SIMPLE_POSITION
        MOV.L       R4,@-R2
        SIMPLE_STORE
}
/* clang-format on */
