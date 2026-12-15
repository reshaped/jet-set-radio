#include "ninja/njcnkfull.h"

/* transform NJD_CV_VNX_D8 vertices, each a position, a packed normal and a
 * 32-bit color. the normal unpacks as in njCnkVertexVNX. NJS_CNK_VERTEX_BUF's
 * col.argb[0] takes the color, and v the transformed normal. vtype is 2,
 * VTYPE_NORMAL_COLOR */
/* clang-format off */
#pragma inline_asm(njCnkVertexVNXD8)
Int njCnkVertexVNXD8(ChunkVertexArgs *args)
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
        DIFFUSE_COLOR
        STORE_VERTEX 2,R6,R9
        MOV.L       @R15+,R9
        MOV.L       @R15+,R8
        RESTORE_SCALES
        .ALIGN      4
?normal_scale:
        .FDATA.S    F'0.001953125
}
/* clang-format on */
