#ifdef NONMATCHING
#include <ninja.h>

#undef njPushMatrixEx
Bool njPushMatrixEx(void)
{
    return zam_njPushMatrixEx();
}
#else
/* clang-format off */
#ifndef __clang__
#include <ninja.h>

/* the stack's 32-byte alignment lets MOVCA.L allocate the stored slot's two
 * cache lines whole. it allocates a line without reading memory, and the
 * stores then fill it */
#pragma inline_asm(njPushMatrixEx)
Bool njPushMatrixEx(void)
{
        .IMPORT     __nj_max_stack_size_
        .IMPORT     __nj_stack_size_
        .IMPORT     __nj_current_matrix_ptr_
; a slot is two cache lines of LINE_SIZE bytes
LINE_SIZE:      .EQU    32
        MOV.L       #__nj_max_stack_size_,R1
        MOV.L       #__nj_stack_size_,R6
        MOV.L       @R1,R3
        MOV.L       @R6,R2
        CMP/GE      R3,R2
        BF          ?room
        RTS
        MOV         #0,R0
?room:
        ADD         #1,R2
        MOV.L       #__nj_current_matrix_ptr_,R1
        MOV.L       R2,@R6
        MOV.L       @R1,R5
        MOVCA.L     R0,@R5
        ADD         #LINE_SIZE,R5
        MOVCA.L     R0,@R5
        ADD         #LINE_SIZE,R5
        FSCHG
        MOV.L       R5,@R1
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
}
#endif
/* clang-format on */
#endif
