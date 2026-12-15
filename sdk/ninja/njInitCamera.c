/* clang-format off */
#ifndef __clang__
#include <ninja.h>

/* the angle of view is 0x2aaa in 1/65536 turns. f_clip's -60000.0 is the
 * float whose bits are 0xc76a6000 */
#pragma inline_asm(njInitCamera)
void njInitCamera(NJS_CAMERA *c)
{
        ADD         #64,R4
        FLDI0       FR0
        FLDI1       FR1
        FMOV.S      FR0,@-R4
        FLDI1       FR2
        FMOV.S      FR1,@-R4
        FNEG        FR2
        FMOV.S      FR0,@-R4
        MOVA        #H'C76A6000,R0
        FMOV.S      FR0,@-R4
        FMOV.S      @R0,FR3
        FMOV.S      FR0,@-R4
        MOV.W       #H'2AAA,R2
        FMOV.S      FR1,@-R4
        MOV         #0,R1
        FMOV.S      FR3,@-R4
        FMOV.S      FR2,@-R4
        MOV.L       R2,@-R4
        MOV.L       R1,@-R4
        FMOV.S      FR2,@-R4
        FMOV.S      FR0,@-R4
        FMOV.S      FR0,@-R4
        FMOV.S      FR0,@-R4
        FMOV.S      FR0,@-R4
        RTS
        FMOV.S      FR0,@-R4
}
#endif
/* clang-format on */
