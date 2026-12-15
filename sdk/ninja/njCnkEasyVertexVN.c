#include "ninja/njcnkvertex.h"

/* the Easy draws' transform of NJD_CV_VN vertices: x, y and z, then a normal of
 * three Floats */
/* clang-format off */
#pragma inline_asm(njCnkEasyVertexVN)
Int njCnkEasyVertexVN(CnkVertexParams *params)
{
        SAVE_LIGHT
        OBJECT_LIGHT
        FMOV.S      @R4+,FR0
        FMOV.S      @R4+,FR15
        OPEN_LIT_STREAM 24
        SCREEN_SCALES FR8,FR9,FR10,FR11
        EASY_BEGIN
?vertex:
        TRANSFORM_XYZ
        FMOV.S      @R3+,FR0
        FMOV.S      @R3+,FR1
        FMOV.S      @R3+,FR2
        FLDI1       FR3
        FIPR        FV12,FV0
        FLDI1       FR0
        ADD         #24,R5
        FDIV        FR6,FR0
        PREF        @R5
        FLDI1       FR1
        FCMP/GT     FR15,FR3
        ADD         #16,R2
        BT          ?lit
        FMOV        FR15,FR3
?lit:
        FCMP/GT     FR1,FR6
        FMOV        FR3,FR1
        BT          ?screen
        ADD         #1,R6
?screen:
        EASY_PACK
        RESTORE_LIGHT
}
/* clang-format on */
