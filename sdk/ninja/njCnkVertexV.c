#include "ninja/njcnkfull.h"

/* transform NJD_CV vertices, each x, y and z. NJS_CNK_VERTEX_BUF's v keeps
 * the position untransformed. vtype is 0, VTYPE_NO_COLOR, and col and both
 * flags are 0 */
/* clang-format off */
#pragma inline_asm(njCnkVertexV)
Int njCnkVertexV(ChunkVertexArgs *args)
{
        SAVE_SCALES
        FULL_STREAM 12,R7
        FULL_BEGIN
?vertex:
        COPY_POSITION
        FULL_DEPTH  12
        CLEAR_ATTRIBUTES
        STORE_VERTEX 0,R6,R7
        RESTORE_SCALES
        .ALIGN      4
} /* clang-format on */
