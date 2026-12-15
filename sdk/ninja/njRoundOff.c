#include <ninja.h> /* NOLINT(misc-include-cleaner) */

#ifdef NONMATCHING
#undef njRoundOff
Float njRoundOff(Float n)
{
    return zam_njRoundOff(n);
}
#else
/* clang-format off */
#pragma inline_asm(njRoundOff)
Float njRoundOff(Float n)
{
        .IMPORT     _floorf
        MOV.L       #_floorf,R0
        FLDI0       FR0
        FCMP/GT     FR4,FR0
        BF/S        ?positive
        FABS        FR4
        STS.L       PR,@-R15
        JSR         @R0
        NOP
        LDS.L       @R15+,PR
        RTS
        FNEG        FR0
?positive:
        JMP         @R0
        NOP
}
/* clang-format on */
#endif
