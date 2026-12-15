#include "ninja/njcnkvertex.h"

/* transform NJD_CV_VN_NF vertices, each a position, a normal and a flags
 * word. the word's high half is the vertex's weight, in units of 1 / 255. its
 * low half is a signed index into params->destination. head is the chunk's
 * header. its bits 8 to 15 number the chunk's pass over a weighted model.
 * pass 0 stores each transformed position and normal, times its weight, at
 * its index. pass 1 adds each to the sums there. any other pass adds too, then
 * projects and lights the sums as njCnkSimpleVertexVN does a vertex. only that
 * last pass counts vertices for the result */
/* clang-format off */
#pragma inline_asm(njCnkSimpleVertexVNNF)
Int njCnkSimpleVertexVNNF(CnkVertexParams *params, Uint32 head)
{
        SAVE_LIGHT
        FMOV.S      @R4+,FR0
        ADD         #4,R4
        MOV.L       @R4+,R1
        FMUL        FR0,FR12
        MOV.L       @R4+,R3
        FMUL        FR0,FR13
        MOV.L       @R4+,R7
        PREF        @R3
        ADD         #4,R4
        FMUL        FR0,FR14
        SCREEN_SCALES FR8,FR9,FR10,FR11
        MOVA        ?weight_scale,R0
        SHLR8       R5
        MOV         R0,R2
        EXTU.B      R5,R0
        MOV         #0,R6
?vertex:
        TRANSFORM_XYZ
        FMOV.S      @R3+,FR0
        FMOV.S      @R3+,FR1
        FMOV.S      @R3+,FR2
        FLDI0       FR3
        FTRV        XMTRX,FV0
; The flag word stores the destination index below the weight.
        MOV.L       @R3+,R4
        EXTS.W      R4,R5
        SHLR16      R4
        SHLL2       R5
        LDS         R4,FPUL
        SHLL2       R5
        FLOAT       FPUL,FR7
        SHLL        R5
        ADD         R7,R5
        FMOV.S      @R2,FR3
        CMP/EQ      #0,R0
        FMUL        FR3,FR7
        BF          ?accumulate
; Start a weighted position and normal, one cache line per vertex.
        MOVCA.L     R0,@R5
        FMUL        FR7,FR2
        FSCHG
        FMUL        FR7,FR1
        ADD         #32,R5
        FMUL        FR7,FR0
        FMOV        DR2,@-R5
        FMUL        FR7,FR6
        FMOV        DR0,@-R5
        FMUL        FR7,FR5
        FMOV        DR6,@-R5
        FMUL        FR7,FR4
        FMOV        DR4,@-R5
        BRA         ?next
        FSCHG
?accumulate:
        PREF        @R5
        CMP/EQ      #1,R0
        BF          ?finish
        FMOV        FR0,FR3
        FMOV        FR7,FR0
        FMOV.S      @R5,FR7
        FMAC        FR0,FR4,FR7
        FMOV.S      FR7,@R5
        ADD         #4,R5
        FMOV.S      @R5,FR7
        FMAC        FR0,FR5,FR7
        FMOV.S      FR7,@R5
        ADD         #4,R5
        FMOV.S      @R5,FR7
        FMAC        FR0,FR6,FR7
        FMOV.S      FR7,@R5
        ADD         #8,R5
        FMOV.S      @R5,FR7
        FMAC        FR0,FR3,FR7
        FMOV.S      FR7,@R5
        ADD         #4,R5
        FMOV.S      @R5,FR7
        FMAC        FR0,FR1,FR7
        FMOV.S      FR7,@R5
        ADD         #4,R5
        FMOV.S      @R5,FR7
        FMAC        FR0,FR2,FR7
        BRA         ?next
        FMOV.S      FR7,@R5
?finish:
        FMOV        FR0,FR3
        FMOV        FR7,FR0
        FMOV.S      @R5+,FR7
        FMAC        FR0,FR4,FR7
        FMOV        FR7,FR4
        FMOV.S      @R5+,FR7
        FMAC        FR0,FR5,FR7
        FMOV        FR7,FR5
        FMOV.S      @R5+,FR7
        FMAC        FR0,FR6,FR7
        FMOV        FR7,FR6
        ADD         #4,R5
        FMOV.S      @R5+,FR7
        FMAC        FR0,FR3,FR7
        FMOV        FR7,FR3
        FMOV.S      @R5+,FR7
        FMAC        FR0,FR1,FR7
        FMOV        FR7,FR1
        FMOV.S      @R5,FR7
        FMAC        FR0,FR2,FR7
        FMOV        FR7,FR2
        ADD         #-24,R5
        FMOV        FR3,FR0
        FLDI1       FR7
        FDIV        FR6,FR7
        FMOV.S      FR6,@R5
        FIPR        FV12,FV0
        ADD         #32,R5
        FMUL        FR9,FR5
        FMOV.S      FR1,@-R5
        FMUL        FR8,FR4
        FMOV.S      FR0,@-R5
        FMUL        FR7,FR5
        FLDI1       FR2
        FMUL        FR7,FR4
        ADD         #-4,R5
        FCMP/GT     FR2,FR6
        FMOV.S      FR3,@-R5
        BT          ?screen
        ADD         #1,R6
?screen:
        FMOV        FR3,FR2
        FMOV.S      FR7,@-R5
        FADD        FR11,FR5
        FMUL        FR3,FR3
        FADD        FR10,FR4
        FMOV.S      FR5,@-R5
        FMUL        FR3,FR3
        FMOV.S      FR4,@-R5
        FMUL        FR3,FR3
        ADD         #16,R5
        FMUL        FR3,FR3
        FMUL        FR2,FR3
        FMOV.S      FR3,@R5
?next:
        DT          R1
        BF/S        ?vertex
        NOP
        RESTORE_LIGHT
        .ALIGN      4
?weight_scale:
        .DATA.L     H'3B808080     ; 1/255 rounded toward zero
}
/* clang-format on */
