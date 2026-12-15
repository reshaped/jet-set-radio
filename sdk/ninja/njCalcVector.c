#include <ninja.h> /* NOLINT(misc-include-cleaner) */

/* under _nj_matrix_flag_, the assembly scales by FSRRA of the squared length,
 * and doesn't test for a zero result. the port leaves a zero result as it is */
#ifdef NONMATCHING
static inline void store_direction(NJS_VECTOR *vd, shz_vec3_t v)
{
    if (_nj_matrix_flag_) {
        v = shz_vec3_normalize_safe(v);
    }
    zam_store_vec3(vd, v);
}

static void __attribute__((noinline, cold))
transform_by(NJS_MATRIX *m, NJS_VECTOR *vs, NJS_VECTOR *vd)
{
    store_direction(vd, zam_transform_vec3(m, zam_load_vec3(vs)));
}

#undef njCalcVector
void njCalcVector(NJS_MATRIX *m, NJS_VECTOR *vs, NJS_VECTOR *vd)
{
    if (m) {
        transform_by(m, vs, vd);
        return;
    }
    store_direction(vd, shz_xmtrx_transform_vec3(zam_load_vec3(vs)));
}
#else
/* clang-format off */
#pragma inline_asm(njCalcVector)
void njCalcVector(NJS_MATRIX *m, NJS_VECTOR *vs, NJS_VECTOR *vd)
{
        .IMPORT     __nj_matrix_flag_
        FMOV.S      @R5+,FR0
        TST         R4,R4
        FMOV.S      @R5+,FR1
        FMOV.S      @R5+,FR2
        BF/S        ?memory
        FLDI0       FR3
        BRA         ?unit
        FTRV        XMTRX,FV0
?memory:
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
        FMOV.S      FR7,FR10
        MOV         #8,R0
        FMOV.S      @(R0,R4),FR4
        MOV         #24,R0
        FMOV.S      @(R0,R4),FR5
        MOV         #40,R0
        FMOV.S      @(R0,R4),FR6
        FLDI0       FR7
        FIPR        FV0,FV4
        FMOV.S      FR10,FR0
        FMOV.S      FR11,FR1
        FMOV.S      FR7,FR2
?unit:
        FLDI0       FR3
        MOV.L       #__nj_matrix_flag_,R3
        MOV.L       @R3,R3
        TST         R3,R3
        BT/S        ?store
        ADD         #12,R6
        FIPR        FV0,FV0
        FSRRA       FR3
        FMUL        FR3,FR2
        FMUL        FR3,FR1
        FMUL        FR3,FR0
?store:
        FMOV.S      FR2,@-R6
        FMOV.S      FR1,@-R6
        RTS
        FMOV.S      FR0,@-R6
}
/* clang-format on */
#endif
