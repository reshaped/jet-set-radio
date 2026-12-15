#include <ninja.h> /* NOLINT(misc-include-cleaner) */

#ifdef NONMATCHING
#undef njScalor
Float njScalor(NJS_VECTOR *v)
{
    return zam_njScalor(v);
}
#else
/* clang-format off */
#pragma inline_asm(njScalor)
Float njScalor(NJS_VECTOR *v)
{
        FLDI0       FR7
        FMOV.S      @R4+,FR4
        FMOV.S      @R4+,FR5
        FMOV.S      @R4+,FR6
        FIPR        FV4,FV4
        FSQRT       FR7
        RTS
        FMOV.S      FR7,FR0
}
/* clang-format on */
#endif
