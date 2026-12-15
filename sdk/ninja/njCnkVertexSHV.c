#include "ninja/njcnkfull.h"

/* transform NJD_CV_SH vertices, each x, y, z and w. it stores what
 * njCnkVertexV stores */
/* clang-format off */
#pragma inline_asm(njCnkVertexSHV)
Int njCnkVertexSHV(ChunkVertexArgs *args)
{
        SAVE_SCALES
        FULL_STREAM 16,R7
        FULL_BEGIN
?vertex:
        FSCHG
        FMOV        @R3+,DR4
        FMOV        @R3+,DR6
        FMOV        DR4,DR8
        FMOV        DR6,DR10
        FTRV        XMTRX,FV4
        FSCHG
        FULL_DEPTH  16
        CLEAR_ATTRIBUTES
        STORE_VERTEX 0,R6,R7
        RESTORE_SCALES
        .ALIGN      4
}
/* clang-format on */
