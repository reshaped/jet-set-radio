#include "ninja/njcnkeasyclip.h"

/* send the strips of list as njCnkEasyPolygon does, clipped at the near
 * plane z = 1. a triangle joins the open strip only if every vertex has ooz
 * above 0 and at most 1. any other triangle ends that strip.
 * njCnkEasyPolygonNearClip draws it if a vertex has ooz above 0 and below 1.
 * _nj_calc_polygon_ gets every strip's length, but _nj_draw_polygon_ gets the
 * vertices sent */
/* clang-format off */
#pragma inline_asm(njCnkEasyPolygonClip)
Uint32 *njCnkEasyPolygonClip(Sint16 *list, EasyVertex *vertices, Uint32 count,
                             Uint32 *sq)
{
        CLIP_BEGIN
        MOVA        ?normal,R0
        FMOV.S      @R0+,FR10
        FMOV.S      @R0+,FR12
        FLDI0       FR0
        FLDI1       FR1
?strip:
        MOV.W       @R4+,R10
        MOV.W       @R4+,R11
        SHLL2       R11
        SHLL2       R11
        ADD         R5,R11
        CLIP_LENGTH
        MOV         #8,R0
        FMOV.S      @(R0,R11),FR5
        MOV.W       @R4+,R12
        SHLL2       R12
        SHLL2       R12
        ADD         R5,R12
        MOV         #8,R0
        FMOV.S      @(R0,R12),FR7
?triangle:
        MOV.W       @R4+,R13
        SHLL2       R13
        SHLL2       R13
        FCMP/GT     FR0,FR5
        ADD         R5,R13
        MOV         #8,R0
        CLIP_TRIANGLE FR1
        ADD         #28,R7
        BF          ?second
        MOV         R11,R0
        FMOV.S      @R0+,FR11
        FMOV.S      @R0+,FR4
        ADD         #4,R0
        FMOV.S      @R0+,FR8
        FMOV.S      FR8,@-R7
        FSCHG
        ADD         #-8,R7
        FMOV        DR4,@-R7
        ADD         #1,R14
        FMOV        DR10,@-R7
        PREF        @R7
        FSCHG
        ADD         #60,R7
?second:
        MOV         R12,R0
        FMOV.S      @R0+,FR11
        FMOV.S      @R0+,FR6
        ADD         #4,R0
        FMOV.S      @R0+,FR8
        FMOV.S      FR8,@-R7
        FSCHG
        ADD         #-8,R7
        FMOV        DR6,@-R7
        ADD         #1,R14
        FMOV        DR10,@-R7
        PREF        @R7
        FSCHG
        BRA         ?advance
        ADD         #32,R7
?outside:
        TST         R14,R14
        BT          ?partial
        MOV         R12,R0
        FMOV.S      @R0+,FR13
        FMOV.S      @R0+,FR6
        ADD         #4,R0
        FMOV.S      @R0+,FR8
        ADD         #28,R7
        FMOV.S      FR8,@-R7
        FSCHG
        ADD         #-8,R7
        FMOV        DR6,@-R7
        ADD         R14,R1
        MOV         #0,R14
        ADD         #1,R1
        FMOV        DR12,@-R7
        FSCHG
        PREF        @R7
        ADD         #32,R7
?partial:
        CLIP_PARTIAL FR1
?advance:
        ADD         R6,R4
        MOV         R4,R0
        FMOV        FR7,FR5
        ADD         #6,R0
        FMOV        FR9,FR7
        PREF        @R0
        DT          R10
        MOV         R12,R11
        BF/S        ?triangle
        MOV         R13,R12
        TST         R14,R14
        BT          ?next
        MOV         R13,R0
        FMOV.S      @R0+,FR13
        FMOV.S      @R0+,FR8
        ADD         #4,R0
        FMOV.S      @R0+,FR6
        ADD         #28,R7
        FMOV.S      FR6,@-R7
        FSCHG
        ADD         #-8,R7
        FMOV        DR8,@-R7
        ADD         R14,R1
        FMOV        DR12,@-R7
        PREF        @R7
        ADD         #1,R1
        FSCHG
        ADD         #32,R7
        CLIP_FINISH
        PUSH_CLIP_STATE
        FMOV.S      FR7,@-R15
        FMOV.S      FR9,@-R15
        FMOV.S      FR10,@-R15
        FMOV.S      FR12,@-R15
        MOV.L       ?nearclip,R0
        CALL_NEAR_CLIP
        FMOV.S      @R15+,FR12
        FMOV.S      @R15+,FR10
        FMOV.S      @R15+,FR9
        FMOV.S      @R15+,FR7
        POP_CLIP_STATE
        FLDI0       FR0
        FLDI1       FR1
        BRA         ?advance
        MOV         R0,R7
        CLIP_CONSTANTS _njCnkEasyPolygonNearClip
}
/* clang-format on */

/* sx, sy and ooz are a vertex as sent. x, y and z are the vertex in view
 * space */
typedef struct {
    Float sx, sy, ooz;
    Float x, y, z;
    Float intensity;
} ClipPoint;

#define DECODE(dst, src)                                                       \
    (dst).z = 1.0F / (src)->ooz;                                               \
    (dst).sx = (src)->x;                                                       \
    (dst).sy = (src)->y;                                                       \
    (dst).ooz = (src)->ooz;                                                    \
    (dst).intensity = (src)->intensity;                                        \
    (dst).x = ((src)->x - cx) * (dst).z * ix;                                  \
    (dst).y = ((src)->y - cy) * (dst).z * iy

#define EMIT(v, command)                                                       \
    sq += 7;                                                                   \
    *(Float *)--sq = (v).intensity;                                            \
    sq -= 2;                                                                   \
    *(Float *)--sq = (v).ooz;                                                  \
    *(Float *)--sq = (v).sy;                                                   \
    *(Float *)--sq = (v).sx;                                                   \
    *--sq = command;                                                           \
    prefetch(sq);                                                              \
    sq += 8

/* send the part of triangle a, b, c beyond z = 1 as one strip at sq. it returns
 * the address after the strip. the strip's vertices are added to
 * _nj_draw_polygon_. while _nj_control_3d_flag_ holds
 * NJD_CONTROL_3D_DISABLE_NEAR_CLIP, it sends nothing */
Uint32 *njCnkEasyPolygonNearClip(EasyVertex *a, EasyVertex *b, EasyVertex *c,
                                 Uint32 *sq)
{
    ClipPoint in[3];
    ClipPoint out[4];
    register Float scale_x, scale_y, cx, cy, ix, iy;
    register Float t, x, y;
    register Int i, j, n;

    if (_nj_control_3d_flag_ & NJD_CONTROL_3D_DISABLE_NEAR_CLIP) {
        return sq;
    }
    scale_x = _nj_screen_.dist * _nj_scr_aspect_x_;
    scale_y = _nj_screen_.dist * _nj_scr_aspect_y_;
    ix = 1.0F / scale_x;
    iy = 1.0F / scale_y;
    cx = _nj_screen_.cx;
    cy = _nj_screen_.cy;
    DECODE(in[0], a);
    DECODE(in[1], b);
    DECODE(in[2], c);

    /* out gets the part beyond z = 1. it takes the edges c to a, a to b and b
     * to c in turn. it holds each vertex beyond the plane and each point where
     * an edge crosses it. one vertex beyond gives three points, and two give
     * four */
    n = 0;
    j = 2;
    for (i = 0; i < 3; i++) {
        if ((in[j].z <= 1.0F) ^ (in[i].z <= 1.0F)) {
            t = (1.0F - in[j].z) / (in[i].z - in[j].z);
            x = in[j].x + (in[i].x - in[j].x) * t;
            y = in[j].y + (in[i].y - in[j].y) * t;
            out[n].sx = x * scale_x + cx;
            out[n].sy = y * scale_y + cy;
            out[n].ooz = 1.0F;
            if (!_nj_flat_model_flag_) {
                if (_nj_cnk_easy_vtype_ != NJD_CV_D8) {
                    out[n].intensity = in[j].intensity +
                                       (in[i].intensity - in[j].intensity) * t;
                } else {
                    INTERPOLATE_D8(*(Uint32 *)&out[n].intensity,
                                   in[j].intensity, in[i].intensity, t);
                }
            }
            n++;
        }
        if (in[i].z > 1.0F) {
            out[n].sx = in[i].sx;
            out[n].sy = in[i].sy;
            out[n].ooz = in[i].ooz;
            if (!_nj_flat_model_flag_) {
                out[n].intensity = in[i].intensity;
            }
            n++;
        }
        j = i;
    }

    /* a flat strip colors each triangle by its last vertex, out[3] or out[2] in
     * the order below. both take c's intensity, and out[0] and out[1] send
     * theirs unset */
    if (_nj_flat_model_flag_) {
        out[2].intensity = in[2].intensity;
        out[3].intensity = in[2].intensity;
    }

    /* out's points run around the polygon. a strip takes a quad's in the order
     * 0, 1, 3, 2 */
    EMIT(out[0], KM_VERTEXPARAM_NORMAL);
    EMIT(out[1], KM_VERTEXPARAM_NORMAL);
    if (n != 3) {
        EMIT(out[3], KM_VERTEXPARAM_NORMAL);
    }
    EMIT(out[2], KM_VERTEXPARAM_ENDOFSTRIP);
    _nj_draw_polygon_ += n;
    return sq;
}
