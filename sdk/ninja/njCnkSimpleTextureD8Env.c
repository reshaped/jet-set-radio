#define NJCNK_ENV_TEXTURE
#include "ninja/njcnksimpleenv.h"
#include "ninja/njcnksimpletexd8env.h"

Uint32 *_njCnkSimpleTextureD8Env(Sint16 *, NJS_CNK_SIMPLE_BUF *, Uint32,
                                 Uint32 *);

/* draw the strips under NJD_CONTROL_3D_ENV_UV_SCROLL, where each UV's offset is
 * 0.5 plus the scroll. _njCnkSimpleTextureD8Env draws them without the flag */
Uint32 *njCnkSimpleTextureD8Env(Sint16 *list, NJS_CNK_SIMPLE_BUF *vertices,
                                Uint32 strips, Uint32 *sq)
{
    register NJS_CNK_SIMPLE_BUF *a, *b, *c;
    register Float *pos;
    register Float x, y, ooz, u, v, diffuse, specular;
    register Int n, run, drawn, calculated;
    register Uint32 user;
    register Float offset_u, offset_v, mirror, winding, area;

    if (_nj_control_3d_flag_ & NJD_CONTROL_3D_ENV_UV_SCROLL) {
        offset_u = _nj_uv_scroll_u_ + 0.5F;
        offset_v = _nj_uv_scroll_v_ + 0.5F;
    } else {
        return _njCnkSimpleTextureD8Env(list, vertices, strips, sq);
    }
    prefetch(list + 3);
    /* strips' bits 14 and 15 count the Sint16s of user data after a triangle */
    user = (strips >> 14) & 3;
    strips &= 0x3fff;
    calculated = drawn = 0;
    mirror = 1.0F;
    if (_nj_control_3d_flag_ & NJD_CONTROL_3D_MIRROR_MODEL) {
        mirror = -1.0F;
    }
    do {
        n = *list++;
        a = &vertices[*list++];
        prefetch(a);
        winding = mirror;
        if (n < 0) {
            n = -n;
            winding = -winding;
        }
        list += 2;
        b = &vertices[*list++];
        run = 0;
        calculated += n;
        n -= 2;
        prefetch(b);
        list += 2;
        do {
            c = &vertices[*list++];
            /* this strip prefetches b a second time, where the other strips
             * prefetch c */
            prefetch(b);
            list += 2;
            area = ((b->x - a->x) * (c->y - b->y) -
                    (b->y - a->y) * (c->x - b->x)) *
                   winding;
            if (area < 0.0F) {
                if (!run) {
                    EMIT_D8_ENV(a, KM_VERTEXPARAM_NORMAL);
                    run++;
                }
                EMIT_D8_ENV(b, KM_VERTEXPARAM_NORMAL);
                run++;
            } else if (run) {
                EMIT_D8_ENV(b, KM_VERTEXPARAM_ENDOFSTRIP);
                run++;
                drawn += run;
                run = 0;
            }
            list += user;
            prefetch(list + 3);
            winding = -winding;
            a = b;
            b = c;
        } while (--n);
        if (run) {
            EMIT_D8_ENV(c, KM_VERTEXPARAM_ENDOFSTRIP);
            run++;
            drawn += run;
        }
    } while (--strips);
    _nj_draw_polygon_ += drawn;
    _nj_calc_polygon_ += calculated;
    return sq;
}

/* the strips without the scroll. each vertex takes u = 0.5 * nx + 0.5 and
 * v = 0.5 * ny + 0.5. every 0.5 is the one constant at the label ?half */
Uint32 *_njCnkSimpleTextureD8Env(Sint16 *list, NJS_CNK_SIMPLE_BUF *vertices,
                                 Uint32 strips, Uint32 *sq)
{
    /* clang-format off */
#pragma asm
; D8 carries packed colors at 16 and 20. Read the normal pair at 24
; only for visible vertices, and restore the pointer before emission.
        .MACRO      READ_NORMAL src,pair
        ADD         #24,\src
        FMOV        @\src,\pair
        ADD         #-24,\src
        .ENDM

        START_STRIPS
        ENV_BEGIN
        SKIP_TEXTURE_UV
        ENV_TRIANGLE
        ENV_TEST
        BF          ?second
        READ_NORMAL R9,DR10
        FMUL        FR5,FR10
        FMOV        @R9+,DR0
        FMUL        FR5,FR11
        FMOV        @R9+,DR2
        ADD         #32,R7
        FADD        FR5,FR10
        FMOV        @R9+,DR6
        FADD        FR5,FR11
        FMOV        DR6,@-R7
        FMOV        DR10,@-R7
        FMOV        DR2,@-R7
        ADD         #1,R12
        FMOV        DR0,@-R7
        ADD         #-24,R9
        MOV.L       R13,@R7
        PREF        @R7
        ADD         #32,R7
?second:
        READ_NORMAL R10,DR12
        FMUL        FR5,FR12
        FMOV        @R10+,DR0
        FMUL        FR5,FR13
        FMOV        @R10+,DR2
        FADD        FR5,FR12
        ADD         #32,R7
        FMOV        @R10+,DR6
        FADD        FR5,FR13
        FMOV        DR6,@-R7
        ADD         #-24,R10
        FMOV        DR12,@-R7
        FMOV        DR2,@-R7
        ADD         #1,R12
        FMOV        DR0,@-R7
        MOV.L       R13,@R7
        PREF        @R7
        BRA         ?advance
        ADD         #32,R7
?close_front:
        BT          ?advance
        READ_NORMAL R10,DR12
        FMOV        @R10+,DR0
        FMUL        FR5,FR12
        FMOV        @R10+,DR2
        FMUL        FR5,FR13
        ADD         #32,R7
        FADD        FR5,FR12
        FMOV        @R10+,DR6
        FADD        FR5,FR13
        FMOV        DR6,@-R7
        ADD         #1,R12
        FMOV        DR12,@-R7
        ADD         #-24,R10
        FMOV        DR2,@-R7
        ADD         R12,R2
        FMOV        DR0,@-R7
        MOV         #0,R12
        MOV.L       R14,@R7
        PREF        @R7
        ADD         #32,R7
?advance:
        MOV         R10,R9
        DT          R8
        ADD         R6,R4
        BF/S        ?triangle
        MOV         R11,R10
        TST         R12,R12
        BT          ?end_strip
        READ_NORMAL R11,DR14
        FMUL        FR5,FR14
        FMOV        @R11+,DR0
        FMUL        FR5,FR15
        FMOV        @R11+,DR2
        FADD        FR5,FR14
        ADD         #32,R7
        FADD        FR5,FR15
        FMOV        @R11+,DR6
        ADD         #-24,R11
        FMOV        DR6,@-R7
        ADD         R12,R2
        FMOV        DR14,@-R7
        FMOV        DR2,@-R7
        ADD         #1,R2
        FMOV        DR0,@-R7
        MOV.L       R14,@R7
        PREF        @R7
        ADD         #32,R7
?end_strip:
        END_STRIPS
        STRIP_CONSTANTS
?half:
        .FDATA.S    F'0.5
?control:
        .DATA.L     __nj_control_3d_flag_
#pragma endasm
    /* clang-format on */
}
