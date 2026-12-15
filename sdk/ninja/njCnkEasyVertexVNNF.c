#include "ninja/njcnkvertex.h"

/* the Easy draws' transform of NJD_CV_VN_NF vertices. it adds each vertex,
 * times its weight, into a record at params->destination. it writes the
 * records directly, not through the store queue.
 *
 * a vertex is x, y and z, a normal of three Floats, then a word. the word's low
 * half indexes the vertex's record, and its high half is its weight in 255ths.
 *
 * header is the vertex chunk's header without CONTINUED, and its bits 8 to 14
 * are the pass. pass 0 sets each record to its weighted vertex, and pass 1
 * adds the weighted vertex in. any other pass adds it in, adds ambient to the
 * intensity and projects the record. in that pass it returns how many records
 * have z at most 1. in passes 0 and 1 it returns 0 */
/* clang-format off */
#pragma inline_asm(njCnkEasyVertexVNNF)
Int njCnkEasyVertexVNNF(CnkVertexParams *params, Uint32 header)
{
        SAVE_LIGHT
        OBJECT_LIGHT
        FMOV.S      @R4+,FR0
        FMOV.S      @R4+,FR15
        MOV.L       @R4+,R1
        FMUL        FR0,FR12
        MOV.L       @R4+,R3
        FMUL        FR0,FR13
        MOV.L       @R4+,R7
        PREF        @R3
        FMUL        FR0,FR14
        ADD         #4,R4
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
        FIPR        FV12,FV0
        MOV.L       @R3+,R4
        EXTS.W      R4,R5
        SHLR16      R4
        SHLL2       R5
        LDS         R4,FPUL
        SHLL2       R5
        FLOAT       FPUL,FR0
        ADD         R7,R5
        FMOV.S      @R2,FR1
        PREF        @R5
        FMUL        FR1,FR0
        CMP/EQ      #0,R0
        BF          ?accumulate
        FMUL        FR0,FR3
        ADD         #16,R5
        FMUL        FR0,FR6
        FMOV.S      FR3,@-R5
        FMUL        FR0,FR5
        FMOV.S      FR6,@-R5
        FMUL        FR0,FR4
        FMOV.S      FR5,@-R5
        BRA         ?next
        FMOV.S      FR4,@-R5
?accumulate:
        CMP/EQ      #1,R0
        BF          ?finish
        FMOV.S      @R5+,FR1
        FMAC        FR0,FR4,FR1
        FMOV.S      @R5+,FR2
        FMAC        FR0,FR5,FR2
        FMOV.S      @R5+,FR8
        FMAC        FR0,FR6,FR8
        FMOV.S      @R5+,FR9
        FMAC        FR0,FR3,FR9
        FMOV.S      FR9,@-R5
        FMOV.S      FR8,@-R5
        FMOV.S      FR2,@-R5
        BRA         ?next
        FMOV.S      FR1,@-R5
?finish:
        FMOV.S      @R5+,FR1
        FMAC        FR0,FR4,FR1
        FMOV        FR1,FR4
        FMOV.S      @R5+,FR1
        FMAC        FR0,FR5,FR1
        FMOV        FR1,FR5
        FMOV.S      @R5+,FR2
        FMAC        FR0,FR6,FR2
        FMOV.S      @R5+,FR1
        FMAC        FR0,FR3,FR1
        FLDI1       FR0
        FADD        FR15,FR1
        FDIV        FR2,FR0
        FCMP/GT     FR15,FR1
        BT          ?lit
        FMOV        FR15,FR1
?lit:
        FMOV.S      FR1,@-R5
        FLDI1       FR3
        FCMP/GT     FR3,FR2
        BT          ?screen
        ADD         #1,R6
?screen:
        FMUL        FR9,FR5
        FMUL        FR8,FR4
        FMUL        FR0,FR5
        FMOV.S      FR0,@-R5
        FMUL        FR0,FR4
        FADD        FR11,FR5
        FMOV.S      FR5,@-R5
        FADD        FR10,FR4
        FMOV.S      FR4,@-R5
?next:
        DT          R1
        BF          ?vertex
        RESTORE_LIGHT
        .ALIGN      4
?weight_scale:
        .DATA.L     H'3B808080     ; 1/255 rounded toward zero
}
/* clang-format on */
