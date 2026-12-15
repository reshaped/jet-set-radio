#include "ninja/njcnkfull.h"

/* transform NJD_CV_D8 vertices, each x, y, z and a 32-bit color.
 * NJS_CNK_VERTEX_BUF's col.argb[0] takes the color, and v keeps the position
 * untransformed. vtype is 1, VTYPE_COLOR */
/* clang-format off */
#pragma inline_asm(njCnkVertexVD8)
Int njCnkVertexVD8(ChunkVertexArgs *args)
{
        SAVE_SCALES
        FULL_STREAM 16,R7
        FULL_BEGIN
?vertex:
        COPY_POSITION
        FULL_DEPTH  16
        DIFFUSE_COLOR
        STORE_VERTEX 1,R6,R7
        RESTORE_SCALES
        .ALIGN      4
} /* clang-format on */
