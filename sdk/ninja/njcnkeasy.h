#ifndef NJCNKEASY_H
#define NJCNKEASY_H

#include "ninja/njcnkeasyvertex.h"

/* the easy strip routines' shared parts. a routine takes the strip list in R4
 * and the EasyVertex records in R5. it takes the strip chunk's count word in
 * R6 and the store queue address in R7. BEGIN_STRIPS moves the strip count,
 * the word's low 14 bits, to R3. R6 then takes the bytes of user data after
 * each triangle's last vertex. that is twice the count in the word's bits 14
 * and 15. FR5 takes the command that goes on with a strip, and endflag the one
 * that ends it. R0 and R1 start at 0, for the counts COUNT_STRIPS adds to
 * _nj_draw_polygon_ and _nj_calc_polygon_ */
/* clang-format off */
#pragma asm
        .MACRO      BEGIN_STRIPS endflag
        .IMPORT     __nj_draw_polygon_
        .IMPORT     __nj_calc_polygon_
        MOV         R6,R3
        MOVA        ?strip_mask,R0
        MOV.L       @R0+,R1
        AND         R1,R3
        MOV         #-14,R2
        SHLD        R2,R6
        MOV         #3,R2
        MOV         #0,R1
        AND         R2,R6
        FMOV.S      @R0+,FR5
        SHLL        R6
        FMOV.S      @R0,\endflag
        MOV         #0,R0
        .ENDM

        .MACRO      COUNT_STRIPS
        MOV.L       ?drawn,R2
        MOV.L       ?tested,R3
        MOV.L       @R2,R4
        MOV.L       @R3,R5
        ADD         R0,R4
        ADD         R1,R5
        MOV.L       R4,@R2
        MOV.L       R5,@R3
        MOV         R7,R0
        MOV.L       @R15+,R8
        .ENDM

        .MACRO      STRIP_CONSTANTS
        .ALIGN      4
?strip_mask:
        .DATA.L     H'00003FFF
        .DATA.L     H'E0000000     ; KM_VERTEXPARAM_NORMAL
        .DATA.L     H'F0000000     ; KM_VERTEXPARAM_ENDOFSTRIP
?drawn:
        .DATA.L     __nj_draw_polygon_
?tested:
        .DATA.L     __nj_calc_polygon_
        .ENDM
#pragma endasm
/* clang-format on */

#endif
