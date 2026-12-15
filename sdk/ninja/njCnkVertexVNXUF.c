#include "ninja/njcnkfull.h"

/* transform NJD_CV_VNX_UF vertices, each a position, a packed normal and a
 * flags word. NJS_CNK_VERTEX_BUF's UserFlag takes the word. the rest is as
 * njCnkVertexVNX leaves it */
/* clang-format off */
#pragma inline_asm(njCnkVertexVNXUF)
Int njCnkVertexVNXUF(ChunkVertexArgs *args)
{
        SAVE_SCALES
        MOV.L       R8,@-R15
        MOV.L       R9,@-R15
        FULL_STREAM 20,R9
        MOVA        ?normal_scale,R0
        LDS.L       @R0+,FPUL
        FULL_BEGIN
?vertex:
        TRANSFORM_XYZ
        TRANSFORM_PACKED R7
        FULL_DEPTH  20
        MOV.L       @R3+,R6
        USER_FLAG
        STORE_VERTEX 0,R6,R9
        MOV.L       @R15+,R9
        MOV.L       @R15+,R8
        RESTORE_SCALES
        .ALIGN      4
?normal_scale:
        .FDATA.S    F'0.001953125
}
/* clang-format on */
