#include "ninja/njcnkfull.h"

/* transform NJD_CV_UF vertices, each x, y, z and a flags word.
 * NJS_CNK_VERTEX_BUF's UserFlag takes the word. the rest is as njCnkVertexV
 * leaves it */
/* clang-format off */
#pragma inline_asm(njCnkVertexVUF)
Int njCnkVertexVUF(ChunkVertexArgs *args)
{
        SAVE_SCALES
        MOV.L       R8,@-R15
        FULL_STREAM 16,R8
        FULL_BEGIN
?vertex:
        COPY_POSITION
        MOV.L       @R3+,R6
        FULL_DEPTH  16
        MOV         #0,R7
        ADD         #64,R2
        MOV.L       R6,@-R2
        MOV.L       R7,@-R2
        MOV.L       R7,@-R2
        MOV.L       R7,@-R2
        STORE_VERTEX 0,R7,R8
        MOV.L       @R15+,R8
        RESTORE_SCALES
        .ALIGN      4
}
/* clang-format on */
