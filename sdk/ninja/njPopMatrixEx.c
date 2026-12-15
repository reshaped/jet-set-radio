#ifdef NONMATCHING
#include <ninja.h>

#undef njPopMatrixEx
Bool njPopMatrixEx(void)
{
    return zam_njPopMatrixEx();
}
#else
/* clang-format off */
#ifndef __clang__
#include <ninja.h>

#pragma inline_asm(njPopMatrixEx)
Bool njPopMatrixEx(void)
{
        .IMPORT     __nj_stack_size_
        .IMPORT     __nj_current_matrix_ptr_
; a slot's bytes, an NJS_MATRIX's
MATRIX_SIZE:    .EQU    64
        MOV.L       #__nj_stack_size_,R5
        MOV.L       @R5,R0
        ADD         #-1,R0
        CMP/PL      R0
        BT          ?pop
        RTS
        MOV         #0,R0
?pop:
        MOV.L       R0,@R5
        MOV.L       #__nj_current_matrix_ptr_,R5
        MOV.L       @R5,R1
        ADD         #-MATRIX_SIZE,R1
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
#endif
/* clang-format on */
#endif
