#include <ninja.h> /* NOLINT(misc-include-cleaner) */

#ifdef NONMATCHING
#undef njGetMatrix
void njGetMatrix(NJS_MATRIX *m)
{
    zam_njGetMatrix(m);
}
#else
/* clang-format off */
/* the body has no RTS of its own. it returns through the one SHC writes after
 * an inline_asm body */
#pragma inline_asm(njGetMatrix)
void njGetMatrix(NJS_MATRIX *m)
{
        ADD         #64,R4
        FRCHG
        FMOV.S      FR15,@-R4
        FMOV.S      FR14,@-R4
        FMOV.S      FR13,@-R4
        FMOV.S      FR12,@-R4
        FMOV.S      FR11,@-R4
        FMOV.S      FR10,@-R4
        FMOV.S      FR9,@-R4
        FMOV.S      FR8,@-R4
        FMOV.S      FR7,@-R4
        FMOV.S      FR6,@-R4
        FMOV.S      FR5,@-R4
        FMOV.S      FR4,@-R4
        FMOV.S      FR3,@-R4
        FMOV.S      FR2,@-R4
        FMOV.S      FR1,@-R4
        FMOV.S      FR0,@-R4
        FRCHG
}
/* clang-format on */
#endif
