#include <ninja.h> /* NOLINT(misc-include-cleaner) */

/* @bug the original tests _nj_stack_size_ - n as unsigned, so an n over the
 * depth passes too. the pop then moves the current slot below the stack's base
 * and loads XMTRX from there. _nj_stack_size_ goes negative. the port returns
 * FALSE for it */
#ifdef NONMATCHING
#undef njPopMatrix
Bool njPopMatrix(Uint32 n)
{
    return zam_njPopMatrix(n);
}
#else
/* clang-format off */
#pragma inline_asm(njPopMatrix)
Bool njPopMatrix(Uint32 n)
{
        .IMPORT     __nj_current_matrix_ptr_
        .IMPORT     __stack_size_
        MOV.L       #__stack_size_,R5
        MOV         #1,R2
        MOV.L       @R5,R3
        SUB         R4,R3
        CMP/HS      R2,R3
        BT          ?pop
        RTS
        MOV         #0,R0
?pop:
        SHLL2       R4
        MOV.L       R3,@R5
        SHLL2       R4
        MOV.L       #__nj_current_matrix_ptr_,R5
        SHLL2       R4
        MOV.L       @R5,R1
        SUB         R4,R1
        MOV.L       R1,@R5
        FSCHG
        FMOV        @R1+,XD0
        FMOV        @R1+,XD2
        FMOV        @R1+,XD4
        FMOV        @R1+,XD6
        FMOV        @R1+,XD8
        FMOV        @R1+,XD10
        FMOV        @R1+,XD12
        FMOV        @R1+,XD14
        FSCHG
        RTS
        MOV         #1,R0
}
/* clang-format on */
#endif
