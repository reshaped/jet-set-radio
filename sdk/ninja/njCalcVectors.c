#include <ninja.h>

/* njCalcVector for the num vectors at vs, into vd. a num of 0 or less does
 * nothing. vd may be vs */
#ifdef NONMATCHING
void njCalcVectors(NJS_MATRIX *m, NJS_VECTOR *vs, NJS_VECTOR *vd, Int num)
{
    Int normalize = _nj_matrix_flag_;
    Int i;

    if (num <= 0) {
        return;
    }
    if (m) {
        for (i = 0; i < num; i++) {
            shz_vec3_t out = zam_transform_vec3(m, zam_load_vec3(&vs[i]));
            if (normalize) {
                out = shz_vec3_normalize_safe(out);
            }
            zam_store_vec3(&vd[i], out);
        }
    } else if (!normalize) {
        zam_xmtrx_transform_vectors(&vs->x, sizeof *vs, &vd->x, sizeof *vd,
                                    (uint32_t)num);
    } else {
        for (i = 0; i < num; i++) {
            shz_vec3_t out = shz_xmtrx_transform_vec3(zam_load_vec3(&vs[i]));
            zam_store_vec3(&vd[i], shz_vec3_normalize_safe(out));
        }
    }
}
#else
/* clang-format off */
#pragma inline_asm(njCalcVectors)
void njCalcVectors(NJS_MATRIX *m, NJS_VECTOR *vs, NJS_VECTOR *vd, Int num)
{
        .IMPORT     __nj_matrix_flag_
        ADD         #12,R6
        MOV.L       ?matrix_flag,R2
        TST         R4,R4
        MOV.L       @R2,R3
        BF          ?memory
        CMP/PL      R7
        BT          ?current
        RTS
        NOP
        .RES.W      1
?matrix_flag:
        .DATA.L     __nj_matrix_flag_
?current:
        FMOV.S      @R5+,FR4
        FMOV.S      @R5+,FR5
        FMOV.S      @R5+,FR6
        FLDI0       FR7
        FTRV        XMTRX,FV4
        TST         R3,R3
        BT          ?store_current
        FLDI0       FR7
        FIPR        FV4,FV4
        FSRRA       FR7
        FMUL        FR7,FR4
        FMUL        FR7,FR5
        FMUL        FR7,FR6
?store_current:
        FMOV.S      FR6,@-R6
        FMOV.S      FR5,@-R6
        FMOV.S      FR4,@-R6
        ADD         #24,R6
        DT          R7
        BF          ?current
        RTS
        NOP
?memory:
        CMP/PL      R7
        BT          ?dot_products
        RTS
        NOP
?dot_products:
        FMOV.S      @R5+,FR0
        FMOV.S      @R5+,FR1
        FMOV.S      @R5+,FR2
        FLDI0       FR3
        MOV         #16,R0
        FMOV.S      @R4,FR4
        FMOV.S      @(R0,R4),FR5
        MOV         #32,R0
        FMOV.S      @(R0,R4),FR6
        FLDI0       FR7
        FIPR        FV0,FV4
        MOV         #4,R0
        FMOV.S      @(R0,R4),FR8
        MOV         #20,R0
        FMOV.S      @(R0,R4),FR9
        MOV         #36,R0
        FMOV.S      @(R0,R4),FR10
        FLDI0       FR11
        FIPR        FV0,FV8
        FMOV        FR7,FR4
        FMOV        FR11,FR5
        MOV         #8,R0
        FMOV.S      @(R0,R4),FR8
        MOV         #24,R0
        FMOV.S      @(R0,R4),FR9
        MOV         #40,R0
        FMOV.S      @(R0,R4),FR10
        FLDI0       FR11
        FIPR        FV0,FV8
        FMOV        FR11,FR6
        TST         R3,R3
        BT          ?store_memory
        FLDI0       FR7
        FIPR        FV4,FV4
        FSRRA       FR7
        FMUL        FR7,FR4
        FMUL        FR7,FR5
        FMUL        FR7,FR6
?store_memory:
        FMOV.S      FR6,@-R6
        FMOV.S      FR5,@-R6
        FMOV.S      FR4,@-R6
        ADD         #24,R6
        DT          R7
        BF          ?dot_products
        RTS
        NOP
}
/* clang-format on */
#endif
