#include <ninja.h> /* NOLINT(misc-include-cleaner) */

#ifdef NONMATCHING
#undef njCos
Float njCos(Angle n)
{
    return zam_njCos(n);
}
#else
/* clang-format off */
#pragma inline_asm(njCos)
Float njCos(Angle n)
{
        EXTU.W      R4,R4
        LDS         R4,FPUL
        FSCA        FPUL,DR0
        RTS
        FMOV.S      FR1,FR0
}
/* clang-format on */
#endif
