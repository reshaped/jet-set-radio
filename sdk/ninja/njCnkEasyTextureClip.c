#include "ninja/njcnkeasyclip.h"

/* send the strips of list as njCnkEasyTexture does, and clip them as
 * njCnkEasyPolygonClip does, with njCnkEasyTextureNearClip. a triangle's three
 * UVs wait in FR10 to FR15. a call moves them to FR4 to FR9,
 * njCnkEasyTextureNearClip's u0 to v2 */
/* clang-format off */
#pragma inline_asm(njCnkEasyTextureClip)
Uint32 *njCnkEasyTextureClip(Sint16 *list, EasyVertex *vertices, Uint32 count,
                             Uint32 *sq, Float uv_scale)
{
        CLIP_BEGIN
        MOV.L       ?normal,R8
        MOV.L       ?endflag,R9
        FMOV        FR4,FR3
        FLDI1       FR2
?strip:
        MOV.W       @R4+,R10
        MOV.W       @R4+,R11
        SHLL2       R11
        MOV.W       @R4+,R0
        SHLL2       R11
        LDS         R0,FPUL
        ADD         R5,R11
        MOV.W       @R4+,R0
        CLIP_LENGTH
        FLOAT       FPUL,FR10
        FMUL        FR3,FR10
        LDS         R0,FPUL
        FLOAT       FPUL,FR11
        FMUL        FR3,FR11
        MOV         #8,R0
        FMOV.S      @(R0,R11),FR5
        MOV.W       @R4+,R12
        SHLL2       R12
        MOV.W       @R4+,R0
        SHLL2       R12
        LDS         R0,FPUL
        ADD         R5,R12
        MOV.W       @R4+,R0
        PREF        @R12
        FLOAT       FPUL,FR12
        FMUL        FR3,FR12
        LDS         R0,FPUL
        FLOAT       FPUL,FR13
        FMUL        FR3,FR13
        MOV         #8,R0
        FMOV.S      @(R0,R12),FR7
?triangle:
        MOV.W       @R4+,R13
        SHLL2       R13
        MOV.W       @R4+,R0
        SHLL2       R13
        LDS         R0,FPUL
        ADD         R5,R13
        MOV.W       @R4+,R0
        FLOAT       FPUL,FR14
        PREF        @R13
        FMUL        FR3,FR14
        FLDI0       FR0
        LDS         R0,FPUL
        FCMP/GT     FR0,FR5
        FLOAT       FPUL,FR15
        MOV         #8,R0
        FMUL        FR3,FR15
        CLIP_TRIANGLE FR2
        ADD         #32,R7
        BF          ?second
        MOV         R11,R0
        FMOV.S      @R0+,FR6
        FMOV.S      @R0+,FR4
        ADD         #4,R0
        FMOV.S      @R0+,FR0
        FMOV        FR0,FR1
        FSCHG
        FSUB        FR2,FR1
        FMOV        DR0,@-R7
        FMOV        DR10,@-R7
        ADD         #1,R14
        FMOV        DR4,@-R7
        FSCHG
        FMOV.S      FR6,@-R7
        MOV.L       R8,@-R7
        PREF        @R7
        ADD         #64,R7
?second:
        MOV         R12,R0
        FMOV.S      @R0+,FR4
        FMOV.S      @R0+,FR6
        ADD         #4,R0
        FMOV.S      @R0+,FR0
        FMOV        FR0,FR1
        FSCHG
        FSUB        FR2,FR1
        FMOV        DR0,@-R7
        FMOV        DR12,@-R7
        ADD         #1,R14
        FMOV        DR6,@-R7
        FSCHG
        FMOV.S      FR4,@-R7
        MOV.L       R8,@-R7
        PREF        @R7
        BRA         ?advance
        ADD         #32,R7
?outside:
        TST         R14,R14
        BT          ?partial
        MOV         R12,R0
        FMOV.S      @R0+,FR4
        FMOV.S      @R0+,FR6
        ADD         #4,R0
        FMOV.S      @R0+,FR0
        ADD         #32,R7
        FMOV        FR0,FR1
        FSCHG
        FSUB        FR2,FR1
        FMOV        DR0,@-R7
        FMOV        DR12,@-R7
        ADD         R14,R1
        FMOV        DR6,@-R7
        MOV         #0,R14
        FSCHG
        ADD         #1,R1
        FMOV.S      FR4,@-R7
        MOV.L       R9,@-R7
        PREF        @R7
        ADD         #32,R7
?partial:
        FLDI0       FR0
        CLIP_PARTIAL FR2
?advance:
        MOV         R12,R11
        ADD         R6,R4
        MOV         R13,R12
        ADD         #6,R4
        FSCHG
        PREF        @R4
        FMOV        DR12,DR10
        ADD         #-6,R4
        FMOV        DR14,DR12
        FSCHG
        DT          R10
        FMOV        FR7,FR5
        BF/S        ?triangle
        FMOV        FR9,FR7
        TST         R14,R14
        BT          ?next
        MOV         R13,R0
        FMOV.S      @R0+,FR4
        FMOV.S      @R0+,FR8
        ADD         #4,R0
        FMOV.S      @R0+,FR0
        ADD         #32,R7
        FMOV        FR0,FR1
        FSCHG
        FSUB        FR2,FR1
        FMOV        DR0,@-R7
        FMOV        DR14,@-R7
        ADD         R14,R1
        FMOV        DR8,@-R7
        FSCHG
        FMOV.S      FR4,@-R7
        MOV.L       R9,@-R7
        ADD         #1,R1
        PREF        @R7
        ADD         #32,R7
        CLIP_FINISH
        PUSH_CLIP_STATE
        FMOV.S      FR3,@-R15
        FMOV.S      FR7,@-R15
        FMOV.S      FR9,@-R15
        MOV.L       ?nearclip,R0
        FMOV        FR10,FR4
        FMOV        FR11,FR5
        FMOV        FR12,FR6
        FMOV        FR13,FR7
        FMOV        FR14,FR8
        FMOV        FR15,FR9
        CALL_NEAR_CLIP
        FMOV.S      @R15+,FR9
        FMOV.S      @R15+,FR7
        FMOV.S      @R15+,FR3
        POP_CLIP_STATE
        FLDI1       FR2
        BRA         ?advance
        MOV         R0,R7
        CLIP_CONSTANTS _njCnkEasyTextureNearClip
}
/* clang-format on */

/* intensity to sx are the packet words EMIT sends for a vertex, last first. x,
 * y and z are the vertex in view space. EMIT reads the words up from intensity
 * as it writes the packet down from its end */
typedef struct {
    Float intensity;
    Float v, u;
    Float ooz, sy, sx;
    Float x, y, z;
} ClipPoint;

#define DECODE(dst, src, s, t)                                                 \
    (dst).z = 1.0F / (src)->ooz;                                               \
    (dst).intensity = (src)->intensity;                                        \
    (dst).u = s;                                                               \
    (dst).v = t;                                                               \
    (dst).sx = (src)->x;                                                       \
    (dst).sy = (src)->y;                                                       \
    (dst).ooz = (src)->ooz;                                                    \
    (dst).x = ((src)->x - cx) * (dst).z * ix;                                  \
    (dst).y = ((src)->y - cy) * (dst).z * iy

#define EMIT(point, command)                                                   \
    src = (Float *)&(point);                                                   \
    sq += 8;                                                                   \
    intensity = *src++;                                                        \
    *(Float *)--sq = intensity - 1.0F;                                         \
    *(Float *)--sq = intensity;                                                \
    *(Float *)--sq = *src++;                                                   \
    *(Float *)--sq = *src++;                                                   \
    *(Float *)--sq = *src++;                                                   \
    *(Float *)--sq = *src++;                                                   \
    *(Float *)--sq = *src;                                                     \
    *--sq = command;                                                           \
    prefetch(sq);                                                              \
    sq += 8

/* njCnkEasyPolygonNearClip for a textured triangle, whose UVs are u0, v0 to
 * u2, v2. each point sent goes out as njCnkEasyTexture sends a vertex */
Uint32 *njCnkEasyTextureNearClip(EasyVertex *a, EasyVertex *b, EasyVertex *c,
                                 Uint32 *sq, Float u0, Float v0, Float u1,
                                 Float v1, Float u2, Float v2)
{
    ClipPoint in[3];
    ClipPoint out[4];
    register Float scale_x, scale_y, cx, cy, ix, iy;
    register Float t, x, y;
    register Int i, j, n;
    register Float *src, *dst;
    register Float intensity;

    if (_nj_control_3d_flag_ & NJD_CONTROL_3D_DISABLE_NEAR_CLIP) {
        return sq;
    }
    scale_x = _nj_screen_.dist * _nj_scr_aspect_x_;
    scale_y = _nj_screen_.dist * _nj_scr_aspect_y_;
    ix = 1.0F / scale_x;
    cx = _nj_screen_.cx;
    cy = _nj_screen_.cy;
    iy = 1.0F / scale_y;
    DECODE(in[0], a, u0, v0);
    DECODE(in[1], b, u1, v1);
    DECODE(in[2], c, u2, v2);

    /* out gets the part beyond z = 1. it takes the edges c to a, a to b and b
     * to c in turn. it holds each vertex beyond the plane and each point where
     * an edge crosses it. one vertex beyond gives three points, and two give
     * four */
    n = 0;
    j = 2;
    for (i = 0; i < 3; i++) {
        if ((in[j].z <= 1.0F) ^ (in[i].z <= 1.0F)) {
            t = (1.0F - in[j].z) / (in[i].z - in[j].z);
            x = (in[j].x + t * (in[i].x - in[j].x)) * scale_x + cx;
            y = (in[j].y + t * (in[i].y - in[j].y)) * scale_y + cy;
            dst = &out[n].x;
            *--dst = x;
            *--dst = y;
            *--dst = 1.0F;
            *--dst = in[j].u + (in[i].u - in[j].u) * t;
            *--dst = in[j].v + (in[i].v - in[j].v) * t;
            if (_nj_cnk_easy_vtype_ != NJD_CV_D8) {
                *--dst =
                    in[j].intensity + (in[i].intensity - in[j].intensity) * t;
            } else {
                INTERPOLATE_D8(*(Uint32 *)--dst, in[j].intensity,
                               in[i].intensity, t);
            }
            n++;
        }
        if (in[i].z > 1.0F) {
            dst = &out[n].x;
            src = &in[i].x;
            *--dst = *--src;
            *--dst = *--src;
            *--dst = *--src;
            *--dst = *--src;
            *--dst = *--src;
            *--dst = *--src;
            n++;
        }
        j = i;
    }

    /* a flat strip colors each triangle by its last vertex, out[3] or out[2] in
     * the order below. both take c's intensity */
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
