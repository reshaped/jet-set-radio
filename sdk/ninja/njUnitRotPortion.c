#include <ninja.h>

#ifdef NONMATCHING
#undef njUnitRotPortion
void njUnitRotPortion(NJS_MATRIX *m)
{
    if (m) {
        Float *e = *m;

        e[0] = 1.0F;
        e[1] = 0.0F;
        e[2] = 0.0F;
        e[4] = 0.0F;
        e[5] = 1.0F;
        e[6] = 0.0F;
        e[8] = 0.0F;
        e[9] = 0.0F;
        e[10] = 1.0F;
    } else {
        shz_vec4_t c0 = shz_xmtrx_read_col(0);
        shz_vec4_t c1 = shz_xmtrx_read_col(1);
        shz_vec4_t c2 = shz_xmtrx_read_col(2);

        shz_xmtrx_write_col(0, shz_vec4_init(1.0F, 0.0F, 0.0F, c0.w));
        shz_xmtrx_write_col(1, shz_vec4_init(0.0F, 1.0F, 0.0F, c1.w));
        shz_xmtrx_write_col(2, shz_vec4_init(0.0F, 0.0F, 1.0F, c2.w));
    }
}
#else
/* clang-format off */
#pragma inline_asm(njUnitRotPortion)
void njUnitRotPortion(NJS_MATRIX *m)
{
        TST         R4,R4
        FLDI1       FR1
        BT/S        ?current
        FLDI0       FR0
        ADD         #44,R4
        FMOV.S      FR1,@-R4
        FMOV.S      FR0,@-R4
        FMOV.S      FR0,@-R4
        ADD         #-4,R4
        FMOV.S      FR0,@-R4
        FMOV.S      FR1,@-R4
        FMOV.S      FR0,@-R4
        ADD         #-4,R4
        FMOV.S      FR0,@-R4
        FMOV.S      FR0,@-R4
        RTS
        FMOV.S      FR1,@-R4
?current:
        FSCHG
        FMOV        DR0,XD4
        FLDI0       FR1
        FMOV        DR0,XD8
        FLDI1       FR0
        FMOV        DR0,XD0
        FMOV        XD2,DR0
        FMOV        XD6,DR2
        FMOV        XD10,DR4
        FLDI0       FR0
        FLDI0       FR2
        FLDI1       FR4
        FMOV        DR0,XD2
        FMOV        DR2,XD6
        FMOV        DR4,XD10
        RTS
        FSCHG
}
/* clang-format on */
#endif
