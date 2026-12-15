#include "ninja/njcnkfull.h"

/* transform NJD_CV_VN vertices, each a position and a normal.
 * NJS_CNK_VERTEX_BUF's v takes the transformed normal. vtype is 0,
 * VTYPE_NO_COLOR, and col and both flags are 0 */
/* clang-format off */
#pragma inline_asm(njCnkVertexVN)
Int njCnkVertexVN(ChunkVertexArgs *args)
{
        SAVE_SCALES
        FULL_STREAM 24,R7
        FULL_BEGIN
?vertex:
        TRANSFORM_XYZ
        NORMAL_XYZ
        FULL_DEPTH  24
        CLEAR_ATTRIBUTES
        STORE_VERTEX 0,R6,R7
        RESTORE_SCALES
        .ALIGN      4
} /* clang-format on */
