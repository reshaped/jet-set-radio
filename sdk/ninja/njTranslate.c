#include <ninja.h> /* NOLINT(misc-include-cleaner) */

#ifdef NONMATCHING
#undef njTranslate
void njTranslate(NJS_MATRIX *m, Float x, Float y, Float z)
{
    if (!m) {
        shz_xmtrx_translate(x, y, z);
        return;
    }
    shz_vec4_deref(&(*m)[12]) = zam_transform(m, shz_vec4_init(x, y, z, 1.0F));
}
#else
/* clang-format off */
#pragma inline_asm(njTranslate)
void njTranslate(NJS_MATRIX *m, Float x, Float y, Float z)
{
        TST         R4,R4
        BF/S        ?memory
        FLDI1       FR7
        FTRV        XMTRX,FV4
        FSCHG
        FMOV        DR4,XD12
        FMOV        DR6,XD14
        RTS
        FSCHG
?memory:
        FMOV.S      @R4,FR0
        MOV         #16,R0
        FMOV.S      @(R0,R4),FR1
        MOV         #32,R0
        FMOV.S      @(R0,R4),FR2
        MOV         #48,R0
        FMOV.S      @(R0,R4),FR3
        FIPR        FV4,FV0
        FMOV.S      FR3,@(R0,R4)
        MOV         #4,R0
        FMOV.S      @(R0,R4),FR0
        MOV         #20,R0
        FMOV.S      @(R0,R4),FR1
        MOV         #36,R0
        FMOV.S      @(R0,R4),FR2
        MOV         #52,R0
        FMOV.S      @(R0,R4),FR3
        FIPR        FV4,FV0
        FMOV.S      FR3,@(R0,R4)
        MOV         #8,R0
        FMOV.S      @(R0,R4),FR0
        MOV         #24,R0
        FMOV.S      @(R0,R4),FR1
        MOV         #40,R0
        FMOV.S      @(R0,R4),FR2
        MOV         #56,R0
        FMOV.S      @(R0,R4),FR3
        FIPR        FV4,FV0
        FMOV.S      FR3,@(R0,R4)
        MOV         #12,R0
        FMOV.S      @(R0,R4),FR0
        MOV         #28,R0
        FMOV.S      @(R0,R4),FR1
        MOV         #44,R0
        FMOV.S      @(R0,R4),FR2
        MOV         #60,R0
        FMOV.S      @(R0,R4),FR3
        FIPR        FV4,FV0
        RTS
        FMOV.S      FR3,@(R0,R4)
}
/* clang-format on */
#endif
