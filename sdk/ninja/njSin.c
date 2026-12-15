#include <ninja.h> /* NOLINT(misc-include-cleaner) */

#ifdef NONMATCHING
#undef njSin
Float njSin(Angle n)
{
    return zam_njSin(n);
}
#else
/* clang-format off */
#pragma inline_asm(njSin)
Float njSin(Angle n)
{
        EXTU.W      R4,R4
        LDS         R4,FPUL
        RTS
        FSCA        FPUL,DR0
}
/* clang-format on */
#endif
