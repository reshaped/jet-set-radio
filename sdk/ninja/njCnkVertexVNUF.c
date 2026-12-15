#include "ninja/njcnkfull.h"

/* transform NJD_CV_VN_UF vertices, each a position, a normal and a flags
 * word. NJS_CNK_VERTEX_BUF's UserFlag takes the word. the rest is as
 * njCnkVertexVN leaves it */
/* clang-format off */
#pragma inline_asm(njCnkVertexVNUF)
Int njCnkVertexVNUF(ChunkVertexArgs *args)
{
        SAVE_SCALES
        FULL_STREAM 28,R7
        FULL_BEGIN
?vertex:
        TRANSFORM_XYZ
        NORMAL_XYZ
        MOV.L       @R3+,R6
        FULL_DEPTH  28
        USER_FLAG
        STORE_VERTEX 0,R6,R7
        RESTORE_SCALES
        .ALIGN      4
}
/* clang-format on */
