#include "ninja/njcnkfull.h"

/* transform NJD_CV_VN_IN vertices, each a position, a normal and a word of
 * two 16-bit intensities. NJS_CNK_VERTEX_BUF's col takes the grays
 * njCnkVertexVIN makes of them, and v the transformed normal. vtype is 3,
 * VTYPE_NORMAL_INTENSITY */
/* clang-format off */
#pragma inline_asm(njCnkVertexVNIN)
Int njCnkVertexVNIN(ChunkVertexArgs *args)
{
        SAVE_SCALES
        MOV.L       R8,@-R15
        MOV.L       R9,@-R15
        FULL_STREAM 28,R8
        FULL_BEGIN
?vertex:
        TRANSFORM_XYZ
        NORMAL_XYZ
        MOV.L       @R3+,R6
        FULL_DEPTH  28
        SPLIT_COLORS
        STORE_INTENSITIES
        STORE_VERTEX 3,R7,R8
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
