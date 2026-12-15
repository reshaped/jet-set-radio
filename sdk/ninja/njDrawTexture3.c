#include <kamui.h>
#include <machine.h>
#include <ninja.h>
#include <sg_xpt.h>

/* a vertex as njCalcPointT3DP projects it. sx and sy are its screen position in
 * pixels. iz is 1 / z, for its z after XMTRX */
typedef struct {
    Uint32 col;
    Float v, u;
    Float iz;
    Float sy, sx;
} NJS_T3DP_VTX;

/* the store queue address of the next vertex. njDrawTexture3DExStart sets it,
 * each njDrawTexture3DExSetData moves it on, and njDrawTexture3DExEnd hands it
 * to njEndVertex */
extern Uint32 *_nj_d3t_sq_ptr_;

Int njCalcPointT3DP(NJS_TEXTURE_VTX *p, Int count, NJS_T3DP_VTX *buf,
                    Float scale_x, Float scale_y, Float cx, Float cy);
Float *njTextureClip3DP(NJS_T3DP_VTX *vtx, Int count, Float *buf);
Float *njTextureNearClip3DP(NJS_T3DP_VTX *a, NJS_T3DP_VTX *b, NJS_T3DP_VTX *c,
                            Float *buf);

/* draw the vertices p[0..count) as one strip of Gouraud-shaded triangles that
 * map the current texture. trans nonzero puts it in the translucent list, and
 * 0 in the opaque. count must be at least 1. nothing is drawn when a vertex's
 * z after XMTRX is past _nj_far_clip_. a vertex at _nj_near_clip_ or nearer
 * sends the strip through njTextureClip3DP */
/* clang-format off */
#pragma inline_asm(njDrawTexture3DEx)
void njDrawTexture3DEx(NJS_TEXTURE_VTX *p, Int count, Int trans)
{
    .IMPORT     __nj_vertex_buf_
    MOV.L       R11,@-R15
    MOV.L       R10,@-R15
    MOV.L       R9,@-R15
    MOV.L       R8,@-R15
    STS.L       PR,@-R15
    MOV         R6,R8
    MOV         R5,R11
    MOV.L       ?ex_screen,R1
    MOV.L       ?ex_aspect_x,R2
    MOV.L       ?ex_aspect_y,R3
    FMOV.S      @R1,FR3
    FMOV.S      @R2,FR4
    ADD         #12,R1
    FMOV.S      @R3,FR5
    FMUL        FR3,FR4
    FMOV.S      @R1+,FR6
    FMUL        FR3,FR5
    MOV.L       ?ex_vertex_buf,R6
    MOV.L       @R6,R6
    MOV.L       ?ex_calc_point,R3
    JSR         @R3
    FMOV.S      @R1+,FR7
    SHLL        R0                  ; T set past the far plane
    BT          ?ex_return
    MOV.L       ?ex_get_kmp,R3
    JSR         @R3
    MOV         R0,R9               ; nonzero if any vertex needs clipping
    TST         R8,R8
    MOV.L       ?ex_color_mode,R3
    MOV.L       ?ex_opaque_mode,R4
    BT          ?ex_opaque
    MOV.L       ?ex_trans_mode,R4
    MOV.L       ?ex_start_trans,R10
    JSR         @R3
    NOP
    BRA         ?ex_start
    NOP
?ex_opaque:
    MOV.L       ?ex_start_opaque,R10
    JSR         @R3
    NOP
?ex_start:
    JSR         @R10
    NOP
    TST         R9,R9
    MOV.L       ?ex_vertex_buf,R4
    MOV.L       @R4,R4
    MOV         R11,R5
    BT          ?ex_strip
    MOV.L       ?ex_clip,R3
    JSR         @R3
    MOV         R0,R6
    BRA         ?ex_end
    MOV         R0,R1
?ex_strip:
    MOV         R0,R1
    ADD         #32,R1
    MOVA        ?ex_cmd_vertex,R0
    FMOV.S      @R0,FR0
?ex_loop:
    FMOV.S      @R4+,FR6
    FMOV.S      @R4+,FR5
    FMOV.S      @R4+,FR4
    FMOV.S      @R4+,FR3
    FMOV.S      @R4+,FR2
    DT          R5
    FMOV.S      @R4+,FR1
    BT          ?ex_last
    FSCHG
    FMOV        DR6,@-R1
    FMOV        DR4,@-R1
    FMOV        DR2,@-R1
    FMOV        DR0,@-R1
    FSCHG
    PREF        @R1
    BRA         ?ex_loop
    ADD         #64,R1
?ex_last:
    MOVA        ?ex_cmd_end,R0
    FMOV.S      @R0,FR0
    FSCHG
    FMOV        DR6,@-R1
    FMOV        DR4,@-R1
    FMOV        DR2,@-R1
    FMOV        DR0,@-R1
    FSCHG
    PREF        @R1
    ADD         #32,R1
?ex_end:
    MOV.L       ?ex_end_vertex,R3
    JSR         @R3
    MOV         R1,R4
    MOV.L       ?ex_set_kmp,R3
    JSR         @R3
    NOP
?ex_return:
    LDS.L       @R15+,PR
    MOV.L       @R15+,R8
    MOV.L       @R15+,R9
    MOV.L       @R15+,R10
    RTS
    MOV.L       @R15+,R11
    .ALIGN      4
?ex_vertex_buf:
    .DATA.L     __nj_vertex_buf_
?ex_screen:
    .DATA.L     __nj_screen_
?ex_aspect_x:
    .DATA.L     __nj_scr_aspect_x_
?ex_aspect_y:
    .DATA.L     __nj_scr_aspect_y_
?ex_get_kmp:
    .DATA.L     _njGetkmPointer
?ex_trans_mode:
    .DATA.L     H'0210000A
?ex_color_mode:
    .DATA.L     _njSetkmColorMode
?ex_start_trans:
    .DATA.L     _njStartVertexTexTrans
?ex_opaque_mode:
    .DATA.L     H'0008000A
?ex_start_opaque:
    .DATA.L     _njStartVertexTexOpaque
?ex_clip:
    .DATA.L     _njTextureClip3DP
?ex_end_vertex:
    .DATA.L     _njEndVertex
?ex_set_kmp:
    .DATA.L     _njSetkmPointer
?ex_cmd_vertex:
    .DATA.L     H'E0000000
?ex_cmd_end:
    .DATA.L     H'F0000000
?ex_calc_point:
    .DATA.L     _njCalcPointT3DP
}
/* clang-format on */

/* project the vertices p[0..count) into buf, keeping their u and v. it returns
 * -1 at the first vertex whose z after XMTRX is past _nj_far_clip_. otherwise
 * it returns 1 if any is at _nj_near_clip_ or nearer, and 0 if none is */
/* clang-format off */
#pragma inline_asm(njCalcPointT3DP)
Int njCalcPointT3DP(NJS_TEXTURE_VTX *p, Int count, NJS_T3DP_VTX *buf,
                    Float scale_x, Float scale_y, Float cx, Float cy)
{
    .IMPORT     __nj_far_clip_
    FMOV.S      FR13,@-R15
    FMOV.S      FR12,@-R15
    MOV         #0,R0
    ADD         #24,R6
    FMOV.S      FR4,FR8
    FMOV.S      FR5,FR9
    MOV.L       ?cp_near_clip,R1
    MOV.L       ?cp_far_clip,R2
    FMOV.S      @R1,FR12
    FMOV.S      @R2,FR13
?cp_loop:
    FMOV.S      @R4+,FR0
    FLDI1       FR3
    FMOV.S      @R4+,FR1
    FMOV.S      @R4+,FR2
    FTRV        XMTRX,FV0
    FMOV.S      @R4+,FR10
    FCMP/GT     FR13,FR2
    FMOV.S      @R4+,FR5
    FDIV        FR2,FR3
    BT          ?cp_far
    FCMP/GT     FR12,FR2
    FMUL        FR8,FR0
    FMOV.S      @R4+,FR4
    FMOV.S      FR0,FR2
    FMUL        FR9,FR1
    FMOV.S      FR1,FR0
    FMUL        FR3,FR0
    FMOV.S      FR2,FR1
    FMUL        FR3,FR1
    FADD        FR7,FR0
    FADD        FR6,FR1
    FMOV.S      FR10,FR2
    FSCHG
    FMOV        DR0,@-R6
    FMOV        DR2,@-R6
    FMOV        DR4,@-R6
    FSCHG
    ADD         #48,R6
    BT          ?cp_next
    MOV         #1,R0
?cp_next:
    DT          R5
    BF          ?cp_loop
    FMOV.S      @R15+,FR12
    RTS
    FMOV.S      @R15+,FR13
?cp_far:
    MOV         #-1,R0
    FMOV.S      @R15+,FR12
    RTS
    FMOV.S      @R15+,FR13
    .ALIGN      4
?cp_near_clip:
    .DATA.L     __nj_near_clip_
?cp_far_clip:
    .DATA.L     __nj_far_clip_
}
/* clang-format on */

/* a KMVERTEX3's words. PUSH_VTX fills one from uBaseRGB down, so buf first
 * moves to COLOR_END, the word past uBaseRGB */
#define VERTEX_WORDS 8
#define COLOR_END 7

/* write vertex p to the 32 bytes at buf as a KMVERTEX3 with command cmd. its
 * offset color is left as it was. the prefetch sends the 32 bytes, and buf
 * ends past them */
#define PUSH_VTX(buf, p, cmd)                                                  \
    {                                                                          \
        (buf) += COLOR_END;                                                    \
        *(Uint32 *)--(buf) = (p)->col;                                         \
        *--(buf) = (p)->v;                                                     \
        *--(buf) = (p)->u;                                                     \
        *--(buf) = (p)->iz;                                                    \
        *--(buf) = (p)->sy;                                                    \
        *--(buf) = (p)->sx;                                                    \
        *(Uint32 *)--(buf) = (cmd);                                            \
        prefetch(buf);                                                         \
        (buf) += VERTEX_WORDS;                                                 \
    }

/* write the triangles of the strip vtx[0..count) to buf, and return buf past
 * them. a triangle whose three vertices are farther than _nj_near_clip_ goes
 * into the current strip. any other triangle ends that strip. if one of its
 * vertices is farther than the near clip, njTextureNearClip3DP clips it.
 * otherwise it is dropped */
Float *njTextureClip3DP(NJS_T3DP_VTX *vtx, Int count, Float *buf)
{
    Int strip = 0;
    Int i;
    Int clipped;
    Float inv_near;
    register NJS_T3DP_VTX *a, *b, *c;

    a = vtx;
    b = &vtx[1];
    inv_near = 1.0F / _nj_near_clip_;
    for (i = 2; i < count; i++) {
        c = &vtx[i];
        clipped = 0;
        if (!(a->iz > 0.0F && a->iz < inv_near && b->iz > 0.0F &&
              b->iz < inv_near && c->iz > 0.0F && c->iz < inv_near)) {
            clipped = 1;
        }
        if (!clipped) {
            if (!strip) {
                PUSH_VTX(buf, a, KM_VERTEXPARAM_NORMAL);
            }
            PUSH_VTX(buf, b, KM_VERTEXPARAM_NORMAL);
            strip++;
        } else {
            if (strip) {
                PUSH_VTX(buf, b, KM_VERTEXPARAM_ENDOFSTRIP);
                strip = 0;
            }
            if ((a->iz > 0.0F && a->iz < inv_near) ||
                (b->iz > 0.0F && b->iz < inv_near) ||
                (c->iz > 0.0F && c->iz < inv_near)) {
                buf = njTextureNearClip3DP(a, b, c, buf);
            }
        }
        a = b;
        b = c;
    }
    if (strip) {
        PUSH_VTX(buf, c, KM_VERTEXPARAM_ENDOFSTRIP);
    }
    return buf;
}

/* the words of a clip record, which SET_CLIP fills down from its end */
#define CLIP_WORDS 9

/* a corner of the triangle njTextureNearClip3DP clips. it holds the projected
 * vertex, and the x, y and z after XMTRX that SET_CLIP recovers from it */
typedef union {
    Float words[CLIP_WORDS];
    struct {
        Float sx, sy, iz;
        Float x, y, z;
        Float u, v;
        Uint32 col;
    } f;
} NJS_T3DP_CLIP;

typedef union {
    Float words[6];
    NJS_T3DP_VTX v;
} NJS_T3DP_OUT;

/* fill record r from vertex p, recovering p's x, y and z after XMTRX. w must
 * point at r, and ends at the next record. z goes in first, because x and y
 * read it back from r */
#define SET_CLIP(r, p)                                                         \
    {                                                                          \
        w += CLIP_WORDS;                                                       \
        *(Uint32 *)--w = (p)->col;                                             \
        *--w = (p)->v;                                                         \
        *--w = (p)->u;                                                         \
        *--w = 1.0F / (p)->iz;                                                 \
        *--w = ((p)->sy - cy) * (r)->f.z * inv_y;                              \
        *--w = ((p)->sx - cx) * (r)->f.z * inv_x;                              \
        *--w = (p)->iz;                                                        \
        *--w = (p)->sy;                                                        \
        *--w = (p)->sx;                                                        \
        w += CLIP_WORDS;                                                       \
    }

/* clip triangle a, b, c to the part farther than _nj_near_clip_. at least one
 * of the three must be that far. write the part to buf as a strip of three or
 * four vertices, and return buf past it. a vertex made on an edge takes the
 * edge's position, texture coordinates and color there */
Float *njTextureNearClip3DP(NJS_T3DP_VTX *a, NJS_T3DP_VTX *b, NJS_T3DP_VTX *c,
                            Float *buf)
{
    NJS_T3DP_CLIP clip[4];
    NJS_T3DP_OUT out[4];
    Float *w, *s, *o;
    register Float scale_x, scale_y, cx, cy, inv_x, inv_y;
    register Float near, inv_near, t;
    register Float x, y, z, u, px, py, pz, pu, pv, nx, ny, nu, nv;
    Float v;
    register Float a0, r0, g0, b0, a1, r1, g1, b1;
    register Float ca, cr, cg, cb;
    register Uint32 col, pcol;
    register Int i, n;

    scale_x = _nj_screen_.dist * _nj_scr_aspect_x_;
    scale_y = _nj_screen_.dist * _nj_scr_aspect_y_;
    inv_x = 1.0F / scale_x;
    inv_y = 1.0F / scale_y;
    cx = _nj_screen_.cx;
    cy = _nj_screen_.cy;
    w = clip[0].words;
    SET_CLIP(&clip[0], a);
    SET_CLIP(&clip[1], b);
    SET_CLIP(&clip[2], c);
    /* clip[3] repeats clip[0], so the third edge runs from c back to a */
    w += CLIP_WORDS;
    s = clip[1].words;
    *(Uint32 *)--w = *(Uint32 *)--s;
    *--w = *--s;
    *--w = *--s;
    *--w = *--s;
    *--w = *--s;
    *--w = *--s;
    *--w = *--s;
    *--w = *--s;
    *--w = *--s;
    n = 0;
    pcol = clip[0].f.col;
    pv = clip[0].f.v;
    pu = clip[0].f.u;
    pz = clip[0].f.z;
    py = clip[0].f.y;
    px = clip[0].f.x;
    o = out[0].words + 6;
    near = _nj_near_clip_;
    inv_near = 1.0F / _nj_near_clip_;
    scale_x *= inv_near;
    scale_y *= inv_near;
    for (i = 1; i < 4; i++) {
        col = clip[i].f.col;
        v = clip[i].f.v;
        u = clip[i].f.u;
        z = clip[i].f.z;
        y = clip[i].f.y;
        x = clip[i].f.x;
        if ((pz <= near) ^ (z <= near)) {
            t = (near - pz) / (z - pz);
            nx = px + t * (x - px);
            ny = py + t * (y - py);
            nu = pu + t * (u - pu);
            nv = pv + t * (v - pv);
            *--o = cx + nx * scale_x;
            *--o = cy + ny * scale_y;
            *--o = inv_near;
            *--o = nu;
            *--o = nv;
            a0 = (Float)((pcol >> 24) & 0xff);
            r0 = (Float)((pcol >> 16) & 0xff);
            g0 = (Float)((pcol >> 8) & 0xff);
            b0 = (Float)(pcol & 0xff);
            a1 = (Float)((col >> 24) & 0xff);
            r1 = (Float)((col >> 16) & 0xff);
            g1 = (Float)((col >> 8) & 0xff);
            b1 = (Float)(col & 0xff);
            ca = a0 + t * (a1 - a0);
            cr = r0 + t * (r1 - r0);
            cg = g0 + t * (g1 - g0);
            cb = b0 + t * (b1 - b0);
            pcol = (Uint32)ca << 24 | (Uint32)cr << 16 | (Uint32)cg << 8 |
                   (Uint32)cb;
            n++;
            *(Uint32 *)--o = pcol;
            o += 12;
        }
        pcol = col;
        if (z > near) {
            n++;
            *--o = clip[i].f.sx;
            *--o = clip[i].f.sy;
            *--o = clip[i].f.iz;
            *--o = u;
            *--o = v;
            *(Uint32 *)--o = col;
            o += 12;
        }
        pv = v;
        pu = u;
        pz = z;
        py = y;
        px = x;
    }
    PUSH_VTX(buf, &out[0].v, KM_VERTEXPARAM_NORMAL);
    PUSH_VTX(buf, &out[1].v, KM_VERTEXPARAM_NORMAL);
    if (n != 3) {
        PUSH_VTX(buf, &out[3].v, KM_VERTEXPARAM_NORMAL);
    }
    PUSH_VTX(buf, &out[2].v, KM_VERTEXPARAM_ENDOFSTRIP);
    return buf;
}

/* start the strips njDrawTexture3DExSetData draws. a trans of 1 puts them in
 * the translucent list, and any other in the opaque. njDrawTexture3DEx takes
 * any nonzero trans as translucent */
void njDrawTexture3DExStart(Int trans)
{
    njGetkmPointer();
    if (trans == 1) {
        njSetkmColorMode(COLOR_MODE_TRANS | COLOR_MODE_TEXTURE);
        _nj_d3t_sq_ptr_ = njStartVertexTexTrans();
    } else {
        njSetkmColorMode(COLOR_MODE_OPAQUE | COLOR_MODE_TEXTURE);
        _nj_d3t_sq_ptr_ = njStartVertexTexOpaque();
    }
}

/* draw the vertices p[0..count) as njDrawTexture3DEx does, in the list
 * njDrawTexture3DExStart chose */
/* clang-format off */
#pragma inline_asm(njDrawTexture3DExSetData)
void njDrawTexture3DExSetData(NJS_TEXTURE_VTX *p, Int count)
{
    MOV.L       R9,@-R15
    STS.L       PR,@-R15
    MOV         R5,R9
    MOV.L       ?sd_screen,R1
    MOV.L       ?sd_aspect_x,R2
    FMOV.S      @R1,FR3
    MOV.L       ?sd_aspect_y,R3
    FMOV.S      @R2,FR4
    ADD         #12,R1
    FMOV.S      @R3,FR5
    FMUL        FR3,FR4
    FMOV.S      @R1+,FR6
    FMUL        FR3,FR5
    MOV.L       ?sd_vertex_buf,R6
    MOV.L       @R6,R6
    MOV.L       ?sd_calc_point,R3
    JSR         @R3
    FMOV.S      @R1+,FR7
    SHLL        R0                  ; T set past the far plane
    BT          ?sd_return
    TST         R0,R0
    MOV.L       ?sd_vertex_buf,R4
    MOV.L       @R4,R4
    MOV         R9,R5
    MOV.L       ?sd_sq_ptr,R1
    MOV.L       @R1,R1
    BT          ?sd_strip
    MOV.L       ?sd_clip,R3
    JSR         @R3
    MOV         R1,R6
    BRA         ?sd_end
    MOV         R0,R1
?sd_strip:
    ADD         #32,R1
    MOVA        ?sd_cmd_vertex,R0
    FMOV.S      @R0,FR0
?sd_loop:
    FMOV.S      @R4+,FR6
    FMOV.S      @R4+,FR5
    FMOV.S      @R4+,FR4
    FMOV.S      @R4+,FR3
    FMOV.S      @R4+,FR2
    DT          R5
    FMOV.S      @R4+,FR1
    BT          ?sd_last
    FSCHG
    FMOV        DR6,@-R1
    FMOV        DR4,@-R1
    FMOV        DR2,@-R1
    FMOV        DR0,@-R1
    FSCHG
    PREF        @R1
    BRA         ?sd_loop
    ADD         #64,R1
?sd_last:
    MOVA        ?sd_cmd_end,R0
    FMOV.S      @R0,FR0
    FSCHG
    FMOV        DR6,@-R1
    FMOV        DR4,@-R1
    FMOV        DR2,@-R1
    FMOV        DR0,@-R1
    FSCHG
    PREF        @R1
    ADD         #32,R1
?sd_end:
    MOV.L       ?sd_sq_ptr,R3
    MOV.L       R1,@R3
?sd_return:
    LDS.L       @R15+,PR
    RTS
    MOV.L       @R15+,R9
    .ALIGN      4
?sd_vertex_buf:
    .DATA.L     __nj_vertex_buf_
?sd_screen:
    .DATA.L     __nj_screen_
?sd_aspect_x:
    .DATA.L     __nj_scr_aspect_x_
?sd_aspect_y:
    .DATA.L     __nj_scr_aspect_y_
?sd_clip:
    .DATA.L     _njTextureClip3DP
?sd_cmd_vertex:
    .DATA.L     H'E0000000
?sd_cmd_end:
    .DATA.L     H'F0000000
?sd_calc_point:
    .DATA.L     _njCalcPointT3DP
?sd_sq_ptr:
    .DATA.L     __nj_d3t_sq_ptr_
}
/* clang-format on */

void njDrawTexture3DExEnd(void)
{
    njEndVertex(_nj_d3t_sq_ptr_);
    njSetkmPointer();
}
