#include <ninja.h>

/* set the horizontal and vertical projection scales, _nj_scr_aspect_x_ and
 * _nj_scr_aspect_y_, to ax and ay */
/* clang-format off */
#pragma inline_asm(njSetAspect)
void njSetAspect(Float ax, Float ay)
{
        .IMPORT     __nj_scr_aspect_x_
        .IMPORT     __nj_scr_aspect_y_
        MOV.L       ?x,R1
        FMOV.S      FR4,@R1
        MOV.L       ?y,R2
        RTS
        FMOV.S      FR5,@R2
        .RES.W      1
?x:
        .DATA.L     __nj_scr_aspect_x_
?y:
        .DATA.L     __nj_scr_aspect_y_
}
/* clang-format on */
