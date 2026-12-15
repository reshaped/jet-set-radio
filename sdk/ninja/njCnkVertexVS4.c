#include "ninja/njcnkfull.h"

/* transform NJD_CV_S4 vertices, each x, y, z and a color word. the word's
 * high half is an ARGB4444 color and its low half an RGB565 one.
 * NJS_CNK_VERTEX_BUF's col.argb[0] takes the ARGB4444 color, each nibble times
 * 17. col.argb[1] takes the RGB565 one as 0x00RRGGBB, each channel's low bits
 * 0. v keeps the position untransformed. vtype is 1, VTYPE_COLOR */
/* clang-format off */
#pragma inline_asm(njCnkVertexVS4)
Int njCnkVertexVS4(ChunkVertexArgs *args)
{
        SAVE_SCALES
        MOV.L       R8,@-R15
        MOV.L       R9,@-R15
        MOV.L       R10,@-R15
        FULL_STREAM 16,R8
        FULL_BEGIN
?vertex:
        COPY_POSITION
        MOV.L       @R3+,R6
        FULL_DEPTH  16
        SPLIT_COLORS
        MOV.L       R0,@-R15
        MOV         #0,R9
        STORE_565   R7
        STORE_4444
        MOV.L       @R15+,R0
        STORE_VERTEX 1,R7,R8
        MOV.L       @R15+,R10
        MOV.L       @R15+,R9
        MOV.L       @R15+,R8
        RESTORE_SCALES
        .ALIGN      4
}
/* clang-format on */
