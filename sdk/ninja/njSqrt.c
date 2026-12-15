#include <ninja.h> /* NOLINT(misc-include-cleaner) */

#ifdef NONMATCHING
#undef njSqrt
Float njSqrt(Float n)
{
    return zam_njSqrt(n);
}

#undef njInvertSqrt
Float njInvertSqrt(Float n)
{
    return zam_njInvertSqrt(n);
}
#else
/* clang-format off */
#pragma inline_asm(njSqrt)
Float njSqrt(Float n)
{
        FLDI0       FR0
        FCMP/GT     FR4,FR0
        BF/S        ?positive
        FMOV        FR4,FR0
        FABS        FR0
        FSQRT       FR0
        RTS
        FNEG        FR0
?positive:
        RTS
        FSQRT       FR0
}
/* clang-format on */

/* clang-format off */
#pragma inline_asm(njInvertSqrt)
Float njInvertSqrt(Float n)
{
        FLDI0       FR0
        FCMP/GT     FR4,FR0
        BF/S        ?positive
        FMOV        FR4,FR0
        FABS        FR0
        FSRRA       FR0
        RTS
        FNEG        FR0
?positive:
        RTS
        FSRRA       FR0
}
/* clang-format on */
#endif
