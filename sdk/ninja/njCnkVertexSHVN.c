#include "ninja/njcnkfull.h"

/* transform NJD_CV_VN_SH vertices, each a position and a normal, four floats
 * apiece. it stores what njCnkVertexVN stores. its prefetch steps 24 bytes a
 * vertex, though a vertex takes 32, so it falls behind the loads. that wastes
 * prefetches but changes no result: a PREF only fills the cache */
/* clang-format off */
#pragma inline_asm(njCnkVertexSHVN)
Int njCnkVertexSHVN(ChunkVertexArgs *args)
{
        SAVE_SCALES
        FULL_STREAM 24,R7
        FULL_BEGIN
?vertex:
        TRANSFORM_XYZW
        FMOV        @R3+,DR8
        FMOV        @R3+,DR10
        FTRV        XMTRX,FV8
        FSCHG
        FULL_DEPTH  24
        CLEAR_ATTRIBUTES
        STORE_VERTEX 0,R6,R7
        RESTORE_SCALES
        .ALIGN      4
}
/* clang-format on */
