#include "ninja/njcnkfull.h"

/* transform NJD_CV_VN_D8 vertices, each a position, a normal and a 32-bit
 * color. NJS_CNK_VERTEX_BUF's col.argb[0] takes the color, and v the
 * transformed normal. vtype is 2, VTYPE_NORMAL_COLOR */
/* clang-format off */
#pragma inline_asm(njCnkVertexVND8)
Int njCnkVertexVND8(ChunkVertexArgs *args)
{
        SAVE_SCALES
        FULL_STREAM 28,R7
        FULL_BEGIN
?vertex:
        TRANSFORM_XYZ
        NORMAL_XYZ
        FULL_DEPTH  28
        DIFFUSE_COLOR
        STORE_VERTEX 2,R6,R7
        RESTORE_SCALES
        .ALIGN      4
} /* clang-format on */
