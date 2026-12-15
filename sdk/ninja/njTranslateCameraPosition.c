#include <ninja.h>

/* add x, y and z to c->px, c->py and c->pz */
/* clang-format off */
#pragma inline_asm(njTranslateCameraPosition)
void njTranslateCameraPosition(NJS_CAMERA *c, Float x, Float y, Float z)
{
        FMOV.S      @R4,FR3
        MOV         #4,R0
        FADD        FR4,FR3
        FMOV.S      FR3,@R4
        FMOV.S      @(R0,R4),FR2
        FADD        FR5,FR2
        FMOV.S      FR2,@(R0,R4)
        MOV         #8,R0
        FMOV.S      @(R0,R4),FR3
        FADD        FR6,FR3
        RTS
        FMOV.S      FR3,@(R0,R4)
}
/* clang-format on */
