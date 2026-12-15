#include "ninja/njcnkfull.h"

/* transform NJD_CV_NF vertices, each x, y, z and a flags word.
 * NJS_CNK_VERTEX_BUF's NinjaFlag takes the word. the rest is as njCnkVertexV
 * leaves it */
/* clang-format off */
#pragma inline_asm(njCnkVertexVNF)
Int njCnkVertexVNF(ChunkVertexArgs *args)
{
        SAVE_SCALES
        FULL_STREAM 16,R7
        FULL_BEGIN
?vertex:
        COPY_POSITION
        FULL_DEPTH  16
        NINJA_FLAG
        STORE_VERTEX 0,R6,R7
        RESTORE_SCALES
        .ALIGN      4
} /* clang-format on */
