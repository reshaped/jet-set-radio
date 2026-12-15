#include <ninja.h>

#ifdef NONMATCHING
#undef njUnitTransPortion
void njUnitTransPortion(NJS_MATRIX *m)
{
    if (m) {
        Float *e = *m;

        e[12] = 0.0F;
        e[13] = 0.0F;
        e[14] = 0.0F;
        e[15] = 1.0F;
    } else {
        shz_xmtrx_write_col(3, shz_vec4_init(0.0F, 0.0F, 0.0F, 1.0F));
    }
}
#else
/* clang-format off */
#pragma inline_asm(njUnitTransPortion)
void njUnitTransPortion(NJS_MATRIX *m)
{
        TST         R4,R4
        FLDI1       FR1
        BT/S        ?current
        FLDI0       FR0
        ADD         #64,R4
        FMOV.S      FR1,@-R4
        FMOV.S      FR0,@-R4
        FMOV.S      FR0,@-R4
        RTS
        FMOV.S      FR0,@-R4
?current:
        FSCHG
        FMOV        DR0,XD14
        FLDI0       FR1
        FMOV        DR0,XD12
        RTS
        FSCHG
}
/* clang-format on */
#endif
