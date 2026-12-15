#include "ninja/njcnkfull.h"

/* transform NJD_CV_IN vertices, each x, y, z and a word of two 16-bit
 * intensities. NJS_CNK_VERTEX_BUF's col.argb[0] takes the high one and
 * col.argb[1] the low one. each becomes a gray: its top byte in red, green and
 * blue, under alpha 0xff. v keeps the position untransformed. vtype is 1,
 * VTYPE_COLOR */
/* clang-format off */
#pragma inline_asm(njCnkVertexVIN)
Int njCnkVertexVIN(ChunkVertexArgs *args)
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
        STORE_INTENSITIES
        STORE_VERTEX 1,R7,R8
        MOV.L       @R15+,R9
        MOV.L       @R15+,R8
        RESTORE_SCALES
        .ALIGN      4
?rgb:
        .DATA.L     H'00010101
?alpha:
        .DATA.L     H'FF000000
}
/* clang-format on */
