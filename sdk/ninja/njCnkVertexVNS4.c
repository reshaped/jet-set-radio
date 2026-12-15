#include "ninja/njcnkfull.h"

/* transform NJD_CV_VN_S4 vertices, each a position, a normal and the color
 * word njCnkVertexVS4 reads. NJS_CNK_VERTEX_BUF's col takes the colors as
 * njCnkVertexVS4 stores them, and v the transformed normal. vtype is 2,
 * VTYPE_NORMAL_COLOR */
/* clang-format off */
#pragma inline_asm(njCnkVertexVNS4)
Int njCnkVertexVNS4(ChunkVertexArgs *args)
{
        SAVE_SCALES
        MOV.L       R8,@-R15
        MOV.L       R9,@-R15
        MOV.L       R10,@-R15
        FULL_STREAM 28,R8
        FULL_BEGIN
?vertex:
        TRANSFORM_XYZ
        NORMAL_XYZ
        MOV.L       @R3+,R6
        FULL_DEPTH  28
        SPLIT_COLORS
        MOV.L       R0,@-R15
        MOV         #0,R9
        STORE_565   R7
        STORE_4444
        MOV.L       @R15+,R0
        STORE_VERTEX 2,R7,R8
        MOV.L       @R15+,R10
        MOV.L       @R15+,R9
        MOV.L       @R15+,R8
        RESTORE_SCALES
        .ALIGN      4
}
/* clang-format on */
