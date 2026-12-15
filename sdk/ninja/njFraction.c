#include <ninja.h>
#include <sg_xpt.h>

Float FracInt;

/* clang-format off */
#pragma inline_asm(njFraction)
Float njFraction(Float n)
{
        .IMPORT     _modff
        MOV.L       #_modff,R0
        MOV.L       #_FracInt,R4
        JMP         @R0
        NOP
}
/* clang-format on */
