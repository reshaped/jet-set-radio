#include <ninja.h> /* NOLINT(misc-include-cleaner) */

#ifdef NONMATCHING
#undef njPushMatrix
Bool njPushMatrix(NJS_MATRIX *m)
{
    return zam_njPushMatrix(m);
}
#else
/* clang-format off */
/* the stack's 32-byte alignment lets MOVCA.L allocate each of a stored slot's
 * two cache lines whole. it allocates a line without reading memory, and the
 * stores then fill it */
#pragma inline_asm(njPushMatrix)
Bool njPushMatrix(NJS_MATRIX *m)
{
        .IMPORT     __max_stack_size_
        .IMPORT     __nj_current_matrix_ptr_
        .IMPORT     __stack_size_
; a slot is MATRIX_SIZE bytes, two cache lines of LINE_SIZE
LINE_SIZE:      .EQU    32
MATRIX_SIZE:    .EQU    64
        MOV.L       #__max_stack_size_,R1
        MOV.L       #__stack_size_,R6
        MOV.L       @R1,R3
        MOV.L       @R6,R2
        CMP/GE      R3,R2
        BF          ?push
        RTS
        MOV         #0,R0
?push:
        ADD         #1,R2
        MOV.L       #__nj_current_matrix_ptr_,R1
        MOV.L       R2,@R6
        MOV.L       @R1,R5
        TST         R4,R4
        MOVCA.L     R0,@R5
        ADD         #LINE_SIZE,R5
        MOVCA.L     R0,@R5
        ADD         #LINE_SIZE,R5
        FSCHG
        FMOV        XD14,@-R5
        FMOV        XD12,@-R5
        FMOV        XD10,@-R5
        FMOV        XD8,@-R5
        FMOV        XD6,@-R5
        FMOV        XD4,@-R5
        FMOV        XD2,@-R5
        FMOV        XD0,@-R5
        FSCHG
        ADD         #MATRIX_SIZE,R5
        BF/S        ?load
        MOV.L       R5,@R1
        MOVCA.L     R0,@R5
        ADD         #LINE_SIZE,R5
        MOVCA.L     R0,@R5
        ADD         #LINE_SIZE,R5
        FSCHG
        FMOV        XD14,@-R5
        FMOV        XD12,@-R5
        FMOV        XD10,@-R5
        FMOV        XD8,@-R5
        FMOV        XD6,@-R5
        FMOV        XD4,@-R5
        FMOV        XD2,@-R5
        FMOV        XD0,@-R5
        FSCHG
        RTS
        MOV         #1,R0
?load:
        FSCHG
        FMOV        @R4+,XD0
        FMOV        @R4+,XD2
        FMOV        @R4+,XD4
        FMOV        @R4+,XD6
        FMOV        @R4+,XD8
        FMOV        @R4+,XD10
        FMOV        @R4+,XD12
        FMOV        @R4+,XD14
        FSCHG
        RTS
        MOV         #1,R0
}
/* clang-format on */
#endif
