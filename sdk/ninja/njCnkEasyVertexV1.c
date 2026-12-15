#include "ninja/njcnkvertex.h"

/* the Easy draws' transform of vertices laid out as NJD_CV's, then a word it
 * steps over. intensity is 1 */
/* clang-format off */
#pragma inline_asm(njCnkEasyVertexV1)
Int njCnkEasyVertexV1(CnkVertexParams *params)
{
        OPEN_STREAM 16
        SCREEN_SCALES FR0,FR1,FR2,FR3
        EASY_BEGIN
        FLDI1       FR11
        FLDI1       FR9
?vertex:
        TRANSFORM_XYZ
        EASY_RECIPROCAL 16
        ADD         #4,R3
        EASY_STORE  FR9
}
/* clang-format on */
