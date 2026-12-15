#include <ninja.h>

/* the most points the projection buffer holds. a textured point takes
 * TEXTURED_WORDS words */
#define MOST_POINTS 32
#define TEXTURED_WORDS 6

Int njDCalcPoint3DT(NJS_POINT3COL *, Int, Float *, Float, Float, Float, Float);
Int njDCalcPoint3DP(NJS_POINT3COL *, Int, Float *, Float, Float, Float, Float);
Float *njTri_Filled_With_Tex(Float *, Int, Float *, Int);
Float *njTri_Wired_With_Tex(Float *, Int, Float *, Int);
Float *njTri_Filled(Float *, Int, Float *, Int);
Float *njTri_Wired(Float *, Int, Float *, Int);

void njDrawPolygon3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    Float projected[MOST_POINTS * TEXTURED_WORDS];
    Float scale_x, scale_y, cx, cy;
    Float *sq;
    Int clip;

    scale_x = _nj_screen_.dist * _nj_scr_aspect_x_;
    scale_y = _nj_screen_.dist * _nj_scr_aspect_y_;
    cx = _nj_screen_.cx;
    cy = _nj_screen_.cy;
    if (attr & NJD_USE_TEXTURE) {
        if ((clip = njDCalcPoint3DT(p, n, projected, scale_x, scale_y, cx,
                                    cy)) != -1) {
            njGetkmPointer();
            if (attr & NJD_TRANSPARENT) {
                njSetkmColorMode(COLOR_MODE_TRANS | COLOR_MODE_TEXTURE);
                sq = njStartVertexTexTrans();
            } else {
                njSetkmColorMode(COLOR_MODE_OPAQUE | COLOR_MODE_TEXTURE);
                sq = njStartVertexTexOpaque();
            }
            if (attr & NJD_FILL) {
                sq = njTri_Filled_With_Tex(projected, n, sq, clip);
            } else {
                sq = njTri_Wired_With_Tex(projected, n, sq, clip);
            }
            njEndVertex((Uint32 *)sq);
            njSetkmPointer();
        }
    } else {
        if ((clip = njDCalcPoint3DP(p, n, projected, scale_x, scale_y, cx,
                                    cy)) != -1) {
            njGetkmPointer();
            if (attr & NJD_TRANSPARENT) {
                njSetkmColorMode(COLOR_MODE_TRANS);
                sq = njStartVertexNonTexTrans();
            } else {
                njSetkmColorMode(COLOR_MODE_OPAQUE);
                sq = njStartVertexNonTexOpaque();
            }
            if (attr & NJD_FILL) {
                sq = njTri_Filled((Float *)projected, n, sq, clip);
            } else {
                sq = njTri_Wired((Float *)projected, n, sq, clip);
            }
            njEndVertex((Uint32 *)sq);
            njSetkmPointer();
        }
    }
}

/* project points->p[0..count) into dst, six words a point. they hold its color,
 * its v and u, 1 / z, and its screen y and x. u and v are points->tex's divided
 * by 256, and points->tex must not be null. it returns -1 at the first point
 * whose z after XMTRX is past _nj_far_clip_. otherwise it returns 1 if any is
 * at _nj_near_clip_ or nearer, and 0 if none is */
/* @bug a null points->col makes only the first point white. the load in the
 * delay slot still moves R7 from 0 to 4. the second point then takes its color
 * from address 4, the third from 8, and so on */
Int njDCalcPoint3DT(NJS_POINT3COL *points, Int count, Float *dst, Float scale_x,
                    Float scale_y, Float cx, Float cy)
{
    /* clang-format off */
#pragma asm
        .IMPORT     __nj_near_clip_
        .IMPORT     __nj_far_clip_

        MOV.L       R9,@-R15
        MOV.L       R8,@-R15
        MOV.L       @R4+,R2
        MOV.L       @R4+,R7
        MOV.L       @R4+,R8
        ADD         #24,R6
        MOV         R2,R4
        MOVA        ?tex_scale,R0
        MOV.L       ?near_clip,R2
        MOV.L       ?far_clip,R3
        FMOV.S      @R0,FR8
        MOV         #0,R0
?point:
        MOV         #0,R1
        FMOV.S      @R4+,FR0
        CMP/EQ      R1,R7
        FLDI1       FR3
        FMOV.S      @R4+,FR1
        FMOV.S      @R4+,FR2
        FTRV        XMTRX,FV0
        FMOV.S      @R3,FR11
        BF/S        ?colored
        MOV.L       @R7+,R9
        MOV.L       #H'FFFFFFFF,R9
?colored:
        FCMP/GT     FR11,FR2
        FDIV        FR2,FR3
        MOV.W       @R8+,R1
        FMOV.S      @R2,FR11
        BT          ?reject
        FMUL        FR4,FR0
        FCMP/GT     FR11,FR2
        FMUL        FR5,FR1
        LDS         R1,FPUL
        FMUL        FR3,FR0
        FLOAT       FPUL,FR9
        MOV.W       @R8+,R1
        FMUL        FR3,FR1
        LDS         R1,FPUL
        FADD        FR6,FR0
        FLOAT       FPUL,FR2
        FADD        FR7,FR1
        FMOV.S      FR0,@-R6
        FMUL        FR8,FR9
        FMOV.S      FR1,@-R6
        FMOV.S      FR3,@-R6
        FMUL        FR8,FR2
        FMOV.S      FR9,@-R6
        FMOV.S      FR2,@-R6
        MOV.L       R9,@-R6
        ADD         #48,R6
        BT          ?next
        MOV         #1,R0
?next:
        DT          R5
        BF          ?point
        MOV.L       @R15+,R8
        RTS
        MOV.L       @R15+,R9
?reject:
        MOV         #-1,R0
        MOV.L       @R15+,R8
        RTS
        MOV.L       @R15+,R9
        .ALIGN      4
?default_color:
        .DATA.L     H'FFFFFFFF
?near_clip:
        .DATA.L     __nj_near_clip_
?far_clip:
        .DATA.L     __nj_far_clip_
?tex_scale:
        .FDATA.S    F'0.00390625   ; 8.8 texture coordinates
#pragma endasm
    /* clang-format on */
}

/* project as njDCalcPoint3DT does, into four words a point. they hold its
 * color, 1 / z, and its screen y and x. points->tex goes unread, and a point is
 * white when points->col is null */
Int njDCalcPoint3DP(NJS_POINT3COL *points, Int count, Float *dst, Float scale_x,
                    Float scale_y, Float cx, Float cy)
{
    /* clang-format off */
#pragma asm
        MOV.L       @R4+,R2
        MOV.L       @R4+,R7
        ADD         #16,R6
        MOV         #0,R1
        MOV         R2,R4
        MOVA        ?default_color,R0
        FMOV.S      @R0,FR10
        MOV.L       ?near_clip,R2
        MOV         #0,R0
        MOV.L       ?far_clip,R3
?point:
        CMP/EQ      R1,R7
        FMOV.S      @R4+,FR0
        FLDI1       FR3
        FMOV.S      @R4+,FR1
        FMOV.S      @R4+,FR2
        FTRV        XMTRX,FV0
        FMOV.S      @R3,FR11
        BT/S        ?colored
        FMOV        FR10,FR9
        FMOV.S      @R7+,FR9
?colored:
        FCMP/GT     FR11,FR2
        FDIV        FR2,FR3
        FMOV.S      @R2,FR8
        BT          ?reject
        FMUL        FR4,FR0
        FCMP/GT     FR8,FR2
        FMUL        FR5,FR1
        FMUL        FR3,FR0
        FMUL        FR3,FR1
        FADD        FR6,FR0
        FADD        FR7,FR1
        FMOV.S      FR0,@-R6
        FMOV.S      FR1,@-R6
        FMOV.S      FR3,@-R6
        FMOV.S      FR9,@-R6
        ADD         #32,R6
        BT          ?next
        MOV         #1,R0
?next:
        DT          R5
        BF          ?point
        RTS
        NOP
?reject:
        RTS
        MOV         #-1,R0
?default_color:
        .DATA.L     H'FFFFFFFF
?near_clip:
        .DATA.L     __nj_near_clip_
?far_clip:
        .DATA.L     __nj_far_clip_
#pragma endasm
    /* clang-format on */
}
