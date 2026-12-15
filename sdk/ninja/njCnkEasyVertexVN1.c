#include "ninja/njcnkvertex.h"

/* the Easy draws' transform of vertices laid out as NJD_CV_VN's, then a word it
 * steps over */
/* clang-format off */
#pragma inline_asm(njCnkEasyVertexVN1)
Int njCnkEasyVertexVN1(CnkVertexParams *params)
{
        SAVE_LIGHT
        OBJECT_LIGHT
        FMOV.S      @R4+,FR0
        FMOV.S      @R4+,FR15
        OPEN_LIT_STREAM 28
        SCREEN_SCALES FR0,FR1,FR2,FR3
        EASY_BEGIN
?vertex:
        TRANSFORM_XYZ
        FMOV.S      @R3+,FR8
        FMOV.S      @R3+,FR9
        FMOV.S      @R3+,FR10
        FLDI1       FR11
        FIPR        FV12,FV8
        FLDI1       FR7
        ADD         #28,R5
        FDIV        FR6,FR7
        PREF        @R5
        ADD         #4,R3
        EASY_SHADE
        RESTORE_LIGHT
}
/* clang-format on */
