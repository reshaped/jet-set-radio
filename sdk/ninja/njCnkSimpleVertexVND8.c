#include "ninja/njcnkvertex.h"

/* transform NJD_CV_VN_D8 vertices, each a position, a normal and a 32-bit
 * color. NJS_CNK_SIMPLE_BUF's inten takes the color as it is, and nx and ny
 * the transformed normal's x and y. the light plays no part. no store reaches
 * spec, which keeps whatever the store queue last held there. no strip draws
 * it: this transform's row in _njCnkVertexFuncTableS picks packed-color modes,
 * which have no COLOR_MODE_OFFSET */
/* clang-format off */
#pragma inline_asm(njCnkSimpleVertexVND8)
Int njCnkSimpleVertexVND8(CnkVertexParams *params)
{
        SAVE_LIGHT
        SIMPLE_LIGHT 28
?vertex:
        TRANSFORM_XYZ
        NORMAL_XYZ
        MOV.L       @R3+,R4
        NORMAL_DEPTH 28
        FMOV.S      FR6,@R2
        ADD         #32,R2
        FMUL        FR1,FR5
        FMOV.S      FR9,@-R2
        FMUL        FR0,FR4
        FMOV.S      FR8,@-R2
        FMUL        FR7,FR5
        FLDI1       FR10
        FMUL        FR7,FR4
        ADD         #-4,R2
        FCMP/GT     FR10,FR6
        BT          ?screen
        ADD         #1,R6
?screen:
        MOV.L       R4,@-R2
        FADD        FR3,FR5
        FMOV.S      FR7,@-R2
        FADD        FR2,FR4
        FMOV.S      FR5,@-R2
        DT          R1
        FMOV.S      FR4,@-R2
        OCBI        @R7
        ADD         #32,R7
        PREF        @R2
        BF/S        ?vertex
        ADD         #28,R2
        RESTORE_LIGHT
}
/* clang-format on */
