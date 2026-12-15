#include "ninja/njcnkfull.h"

/* transform NJD_CV_VN_NF vertices, each a position, a normal and a flags
 * word. NJS_CNK_VERTEX_BUF's NinjaFlag takes the word. the rest is as
 * njCnkVertexVN leaves it. unlike njCnkSimpleVertexVNNF, this transform
 * weights nothing by the word */
/* clang-format off */
#pragma inline_asm(njCnkVertexVNNF)
Int njCnkVertexVNNF(ChunkVertexArgs *args)
{
        SAVE_SCALES
        FULL_STREAM 28,R7
        FULL_BEGIN
?vertex:
        TRANSFORM_XYZ
        NORMAL_XYZ
        FULL_DEPTH  28
        NINJA_FLAG
        STORE_VERTEX 0,R6,R7
        RESTORE_SCALES
        .ALIGN      4
} /* clang-format on */
