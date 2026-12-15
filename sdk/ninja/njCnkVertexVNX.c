#include "ninja/njcnkfull.h"

/* transform NJD_CV_VNX vertices, each a position and a packed normal. the
 * normal's x, y and z are signed 10-bit fields at bits 20, 10 and 0. a field's
 * unit is 1 / 512. it stores what njCnkVertexVN stores */
/* clang-format off */
#pragma inline_asm(njCnkVertexVNX)
Int njCnkVertexVNX(ChunkVertexArgs *args)
{
        SAVE_SCALES
        MOV.L       R9,@-R15
        MOV.L       R8,@-R15
        FULL_STREAM 16,R7
        MOVA        ?normal_scale,R0
        LDS.L       @R0+,FPUL
        FULL_BEGIN
?vertex:
        TRANSFORM_XYZ
        TRANSFORM_PACKED R9
        FULL_DEPTH  16
        CLEAR_ATTRIBUTES
        STORE_VERTEX 0,R6,R7
        MOV.L       @R15+,R8
        MOV.L       @R15+,R9
        RESTORE_SCALES
        .ALIGN      4
?normal_scale:
        .FDATA.S    F'0.001953125
}
/* clang-format on */
