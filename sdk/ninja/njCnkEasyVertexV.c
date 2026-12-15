#include "ninja/njcnkvertex.h"

/* the Easy draws' transform of NJD_CV vertices: x, y and z, three Floats.
 * intensity is 1 */
/* clang-format off */
#pragma inline_asm(njCnkEasyVertexV)
Int njCnkEasyVertexV(CnkVertexParams *params)
{
        OPEN_STREAM 12
        SCREEN_SCALES FR0,FR1,FR2,FR3
        EASY_BEGIN
        FLDI1       FR11
        FLDI1       FR9
?vertex:
        TRANSFORM_XYZ
        EASY_RECIPROCAL 12
        EASY_STORE  FR9
}
/* clang-format on */
