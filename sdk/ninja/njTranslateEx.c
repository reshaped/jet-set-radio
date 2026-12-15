#include <ninja.h> /* NOLINT(misc-include-cleaner) */

#ifdef NONMATCHING
#undef njTranslateEx
void njTranslateEx(NJS_VECTOR *v)
{
    zam_njTranslateEx(v);
}
#else
/* clang-format off */
#pragma inline_asm(njTranslateEx)
void njTranslateEx(NJS_VECTOR *v)
{
        FMOV.S      @R4+,FR4
        FMOV.S      @R4+,FR5
        FMOV.S      @R4+,FR6
        FLDI1       FR7
        FTRV        XMTRX,FV4
        FSCHG
        FMOV        DR4,XD12
        FMOV        DR6,XD14
        RTS
        FSCHG
}
/* clang-format on */
#endif
