#include <ninja.h> /* NOLINT(misc-include-cleaner) */

/* the tangent of n, an angle in 1/65536 turns, as FSCA's sine of n over its
 * cosine. only n's low 16 bits count: they span one turn */
#ifdef NONMATCHING
#undef njTan
Float njTan(Angle n)
{
    return zam_njTan(n);
}
#else
/* clang-format off */
#pragma inline_asm(njTan)
Float njTan(Angle n)
{
        EXTU.W      R4,R4
        LDS         R4,FPUL
        FSCA        FPUL,DR0
        RTS
        FDIV        FR1,FR0
}
/* clang-format on */
#endif
