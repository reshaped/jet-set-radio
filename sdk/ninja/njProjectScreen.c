#include <ninja.h> /* NOLINT(misc-include-cleaner) */

#ifdef NONMATCHING
/* dist * coord, then * inv_z, then * aspect, in the original's order.
 * shz_opaquef keeps fast math from reordering the products */
static inline Float project_axis(Float coord, Float inv_z, Float aspect,
                                 Float center)
{
    Float offset = shz_opaquef(_nj_screen_.dist * coord);
    offset = shz_opaquef(offset * inv_z);
    return center + shz_opaquef(offset * aspect);
}

void njProjectScreen(NJS_MATRIX *m, NJS_POINT3 *p3, NJS_POINT2 *p2)
{
    shz_vec3_t view;

    if (m) {
        view = zam_transform(m, shz_vec4_init(p3->x, p3->y, p3->z, 1.0F)).xyz;
    } else {
        view = shz_xmtrx_transform_point3(zam_load_vec3(p3));
    }
    Float inv_z = 1.0F / view.z;
    p2->x = project_axis(view.x, inv_z, _nj_scr_aspect_x_, _nj_screen_.cx);
    p2->y = project_axis(view.y, inv_z, _nj_scr_aspect_y_, _nj_screen_.cy);
}
#else
/* clang-format off */
#pragma inline_asm(njProjectScreen)
void njProjectScreen(NJS_MATRIX *m, NJS_POINT3 *p3, NJS_POINT2 *p2)
{
        .IMPORT     __nj_scr_aspect_x_
        .IMPORT     __nj_scr_aspect_y_
        .IMPORT     __nj_screen_
        MOV.L       #__nj_screen_,R3
        TST         R4,R4
        BF          ?memory
        FMOV.S      @R5+,FR4
        FLDI1       FR7
        FMOV.S      @R5+,FR5
        FMOV.S      @R5,FR6
        FTRV        XMTRX,FV4
?divide:
        FLDI1       FR7
        FDIV        FR6,FR7
        FMOV.S      @R3,FR2
        FMUL        FR4,FR2
        FMUL        FR7,FR2
        MOV.L       #__nj_scr_aspect_x_,R2
        FMOV.S      @R2,FR1
        FMUL        FR1,FR2
        MOV         #12,R0
        FMOV.S      @(R0,R3),FR1
        FADD        FR1,FR2
        FMOV.S      @R3,FR3
        FMUL        FR5,FR3
        FMUL        FR7,FR3
        MOV.L       #__nj_scr_aspect_y_,R2
        FMOV.S      @R2,FR1
        FMUL        FR1,FR3
        MOV         #16,R0
        FMOV.S      @(R0,R3),FR1
        FADD        FR1,FR3
        MOV         #4,R0
        FMOV.S      FR2,@R6
        RTS
        FMOV.S      FR3,@(R0,R6)
?memory:
        FMOV.S      @R5+,FR8
        FLDI1       FR11
        FMOV.S      @R5+,FR9
        FMOV.S      @R5,FR10
        MOV         #16,R0
        FMOV.S      @R4,FR0
        FMOV.S      @(R0,R4),FR1
        MOV         #32,R0
        FMOV.S      @(R0,R4),FR2
        MOV         #48,R0
        FMOV.S      @(R0,R4),FR3
        FIPR        FV8,FV0
        FMOV.S      FR3,FR4
        MOV         #4,R0
        FMOV.S      @(R0,R4),FR0
        MOV         #20,R0
        FMOV.S      @(R0,R4),FR1
        MOV         #36,R0
        FMOV.S      @(R0,R4),FR2
        MOV         #52,R0
        FMOV.S      @(R0,R4),FR3
        FIPR        FV8,FV0
        FMOV.S      FR3,FR5
        MOV         #8,R0
        FMOV.S      @(R0,R4),FR0
        MOV         #24,R0
        FMOV.S      @(R0,R4),FR1
        MOV         #40,R0
        FMOV.S      @(R0,R4),FR2
        MOV         #56,R0
        FMOV.S      @(R0,R4),FR3
        FIPR        FV8,FV0
        BRA         ?divide
        FMOV.S      FR3,FR6
}
/* clang-format on */
#endif
