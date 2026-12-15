#include "ninja/njcnkmodel.h"

/* project args->count positions, three Floats each, through XMTRX into the
 * ModifierVertex records at args->destination. it writes them through the
 * store queue at args->queue. it invalidates the destination's cache line for
 * each 32 bytes. a position with z at most 0.00001 takes ooz 100000. it
 * returns the number of such positions */
/* clang-format off */
#pragma inline_asm(njCnkModVertex)
Int njCnkModVertex(ChunkVertexArgs *args)
{
        MOV.L       @R4+,R1
        MOV.L       @R4+,R3
        MOV.L       @R4+,R7
        PREF        @R3
        MOV.L       @R4+,R2
        MOV         R3,R5
        ADD         #12,R5
        FMOV.S      @R4+,FR0
        FMOV.S      @R4+,FR1
        FMOV.S      @R4+,FR2
        FMOV.S      @R4+,FR3
        MOVA        ?depth_limits,R0
        FMOV.S      @R0+,FR8
        FMOV.S      @R0,FR9
        PREF        @R5
        MOV         #0,R0
        MOV         #0,R6
?project:
        FMOV.S      @R3+,FR4
        FMOV.S      @R3+,FR5
        FMOV.S      @R3+,FR6
        FLDI1       FR7
        FTRV        XMTRX,FV4
        ADD         #12,R5
        FLDI1       FR7
        PREF        @R5
        FDIV        FR6,FR7
        ADD         #16,R2
        FMOV.S      FR6,@-R2
        FCMP/GT     FR8,FR6
        BT          ?screen
        ADD         #1,R6
        FMOV        FR9,FR7
?screen:
        FMUL        FR1,FR5
        FMUL        FR0,FR4
        FMUL        FR7,FR5
        FMOV.S      FR7,@-R2
        FMUL        FR7,FR4
        FADD        FR3,FR5
        ADD         #1,R0
        FMOV.S      FR5,@-R2
        TST         #1,R0
        FADD        FR2,FR4
        BF/S        ?next
        FMOV.S      FR4,@-R2
        OCBI        @R7
        ADD         #32,R7
        PREF        @R2
?next:
        DT          R1
        BF/S        ?project
        ADD         #16,R2
        TST         #1,R0
        BT          ?done
        OCBI        @R7
        PREF        @R2
?done:
        RTS
        MOV         R6,R0
?depth_limits:
        .FDATA.S    F'0.00001
        .FDATA.S    F'100000.0
}
/* clang-format on */
