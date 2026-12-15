#include "ninja/njcnkvertex.h"

/* the Easy draws' transform of NJD_CV_SH vertices: x, y, z and w, four Floats.
 * all four go through XMTRX, so w scales XMTRX's translation. intensity is 1 */
/* clang-format off */
#pragma inline_asm(njCnkEasyVertexSHV)
Int njCnkEasyVertexSHV(CnkVertexParams *params)
{
        OPEN_STREAM 16
        SCREEN_SCALES FR0,FR1,FR2,FR3
        EASY_BEGIN
        FLDI1       FR11
        FLDI1       FR9
?vertex:
        TRANSFORM_XYZW
        EASY_RECIPROCAL 16
        FSCHG
        EASY_STORE  FR9
}
/* clang-format on */
