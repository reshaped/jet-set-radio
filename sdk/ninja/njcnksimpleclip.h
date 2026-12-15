#ifndef NJCNKSIMPLECLIP_H
#define NJCNKSIMPLECLIP_H

/* the steps a simple strip routine takes around a call to its near clipper. the
 * strip loop runs with FPSCR.SZ set, for its paired moves, and a C call needs
 * it clear. SAVE_TRIANGLE clears it. it then pushes R1 to R6 and the float
 * registers FR4, FR5 and FR9 to FR11. the call may change them. CLIP_UV moves a
 * textured clipper's three UV pairs and ambient into its parameters, FR4 to
 * FR10. RESTORE_TRIANGLE takes the clipper's result, the queue address after
 * what it sent, into R7, and pops the rest. the strip routine sets SZ again
 * with its own FSCHG */
/* clang-format off */
#pragma asm
        .MACRO      SAVE_TRIANGLE
        FSCHG
        MOV.L       R1,@-R15
        MOV.L       R2,@-R15
        MOV.L       R3,@-R15
        MOV.L       R4,@-R15
        MOV.L       R5,@-R15
        MOV.L       R6,@-R15
        FMOV.S      FR4,@-R15
        FMOV.S      FR5,@-R15
        FMOV.S      FR9,@-R15
        FMOV.S      FR10,@-R15
        FMOV.S      FR11,@-R15
        .ENDM

        .MACRO      CLIP_UV
        FMOV        FR10,FR4
        FMOV        FR11,FR5
        FMOV        FR12,FR6
        FMOV        FR13,FR7
        FMOV        FR14,FR8
        FMOV        FR15,FR9
        FMOV        FR0,FR10
        .ENDM

        .MACRO      RESTORE_TRIANGLE
        MOV         R0,R7
        FMOV.S      @R15+,FR11
        FMOV.S      @R15+,FR10
        FMOV.S      @R15+,FR9
        FMOV.S      @R15+,FR5
        FMOV.S      @R15+,FR4
        MOV.L       @R15+,R6
        MOV.L       @R15+,R5
        MOV.L       @R15+,R4
        MOV.L       @R15+,R3
        MOV.L       @R15+,R2
        MOV.L       @R15+,R1
        .ENDM
#pragma endasm
/* clang-format on */

#endif
