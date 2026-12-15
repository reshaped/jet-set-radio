#include "ninja/njcnkfull.h"

/* transform NJD_CV_S5 vertices, each x, y, z and a word of two RGB565 colors.
 * NJS_CNK_VERTEX_BUF's col.argb[0] takes the high one and col.argb[1] the low
 * one. each becomes 0xffRRGGBB, a channel's low bits 0. v keeps the position
 * untransformed. vtype is 1, VTYPE_COLOR */
/* clang-format off */
#pragma inline_asm(njCnkVertexVS5)
Int njCnkVertexVS5(ChunkVertexArgs *args)
{
        SAVE_SCALES
        MOV.L       R8,@-R15
        MOV.L       R9,@-R15
        FULL_STREAM 16,R8
        FULL_BEGIN
?vertex:
        COPY_POSITION
        MOV.L       @R3+,R6
        FULL_DEPTH  16
        SPLIT_COLORS
        MOV.L       R0,@-R15
        MOV.L       ?alpha,R9
        STORE_565   R7
        MOV.L       ?alpha,R9
        STORE_565   R6
        MOV.L       @R15+,R0
        STORE_VERTEX 1,R7,R8
        MOV.L       @R15+,R9
        MOV.L       @R15+,R8
        RESTORE_SCALES
        .ALIGN      4
?alpha:
        .DATA.L     H'0000FF00
}
/* clang-format on */
