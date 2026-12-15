#include <ninja.h>

#ifdef NONMATCHING
void njCalcPoints(NJS_MATRIX *m, NJS_POINT3 *ps, NJS_POINT3 *pd, Int num)
{
    Int i;

    if (num <= 0) {
        return;
    }
    if (m) {
        for (i = 0; i < num; i++) {
            shz_vec4_t v = shz_vec4_init(ps[i].x, ps[i].y, ps[i].z, 1.0F);
            zam_store_vec3(&pd[i], zam_transform(m, v).xyz);
        }
    } else {
        zam_xmtrx_transform_points(&ps->x, sizeof *ps, &pd->x, sizeof *pd,
                                   (uint32_t)num);
    }
}
#else
/* clang-format off */
#ifndef __clang__

/* a null m takes the points through XMTRX two to a pass, in FV0 and FV4 by
 * turns. any other m is read from memory for every point, a column for each
 * inner product */
/* @bug with a null matrix the loop preloads ps[num], one point past the
 * array */
#pragma inline_asm(njCalcPoints)
void njCalcPoints(NJS_MATRIX *m, NJS_POINT3 *ps, NJS_POINT3 *pd, Int num)
{
        CMP/PL      R7
        BF          ?done
        TST         R4,R4
        BF          ?memory
        ADD         #12,R6
        FMOV.S      @R5+,FR0
        FMOV.S      @R5+,FR1
        FMOV.S      @R5+,FR2
        FLDI1       FR3
?pair:
        FTRV        XMTRX,FV0
        FMOV.S      @R5+,FR4
        FMOV.S      @R5+,FR5
        FMOV.S      @R5+,FR6
        FLDI1       FR7
        FMOV.S      FR2,@-R6
        FMOV.S      FR1,@-R6
        FMOV.S      FR0,@-R6
        DT          R7
        BT          ?done
        ADD         #24,R6
        FTRV        XMTRX,FV4
        FMOV.S      @R5+,FR0
        FMOV.S      @R5+,FR1
        FMOV.S      @R5+,FR2
        FLDI1       FR3
        FMOV.S      FR6,@-R6
        FMOV.S      FR5,@-R6
        FMOV.S      FR4,@-R6
        DT          R7
        BF/S        ?pair
        ADD         #24,R6
?done:
        RTS
        NOP
?memory:
        FMOV.S      @R4,FR4
        MOV         #16,R0
        FMOV.S      @R5+,FR0
        FMOV.S      @(R0,R4),FR5
        FMOV.S      @R5+,FR1
        ADD         #16,R0
        FMOV.S      @R5+,FR2
        FMOV.S      @(R0,R4),FR6
        ADD         #16,R0
        FLDI1       FR3
        FMOV.S      @(R0,R4),FR7
?point:
        MOV         #4,R0
        FIPR        FV0,FV4
        FMOV.S      @(R0,R4),FR8
        ADD         #16,R0
        FMOV.S      @(R0,R4),FR9
        ADD         #16,R0
        FMOV.S      @(R0,R4),FR10
        ADD         #16,R0
        FMOV.S      @(R0,R4),FR11
        FMOV.S      FR7,@R6
        FIPR        FV0,FV8
        MOV         #8,R0
        ADD         #4,R6
        FMOV.S      @(R0,R4),FR4
        ADD         #16,R0
        FMOV.S      @(R0,R4),FR5
        ADD         #16,R0
        FMOV.S      @(R0,R4),FR6
        ADD         #16,R0
        FMOV.S      @(R0,R4),FR7
        FMOV.S      FR11,@R6
        DT          R7
        FIPR        FV0,FV4
        ADD         #4,R6
        BT/S        ?memory_done
        FMOV.S      FR7,@R6
        MOV         #16,R0
        FMOV.S      @R4,FR4
        FMOV.S      @R5+,FR0
        FMOV.S      @(R0,R4),FR5
        FMOV.S      @R5+,FR1
        ADD         #16,R0
        FMOV.S      @R5+,FR2
        FMOV.S      @(R0,R4),FR6
        ADD         #16,R0
        ADD         #4,R6
        FLDI1       FR3
        BRA         ?point
        FMOV.S      @(R0,R4),FR7
?memory_done:
        RTS
        NOP
}
#endif
/* clang-format on */
#endif
