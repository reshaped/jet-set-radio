#define NJCNK_ENV_TEXTURE
#include "ninja/njcnksimpleenvdb.h"

Uint32 *_njCnkSimpleTextureEnvDb(Sint16 *, NJS_CNK_SIMPLE_BUF *, Uint32,
                                 Uint32 *, Float);

/* draw the strips under NJD_CONTROL_3D_ENV_UV_SCROLL, where each UV's offset is
 * 0.5 plus the scroll. _njCnkSimpleTextureEnvDb draws them without the flag */
Uint32 *njCnkSimpleTextureEnvDb(Sint16 *list, NJS_CNK_SIMPLE_BUF *vertices,
                                Uint32 strips, Uint32 *sq, Float ambient)
{
    register NJS_CNK_SIMPLE_BUF *a, *b, *c;
    register Float *pos;
    register Float x, y, ooz, diffuse, specular;
    register Float ua, va, ub, vb, uc, vc;
    register Int n, front, back, drawn, calculated;
    register Uint32 user;
    register Float offset_u, offset_v, mirror, winding, area;

    if (_nj_control_3d_flag_ & NJD_CONTROL_3D_ENV_UV_SCROLL) {
        offset_u = _nj_uv_scroll_u_ + 0.5F;
        offset_v = _nj_uv_scroll_v_ + 0.5F;
    } else {
        return _njCnkSimpleTextureEnvDb(list, vertices, strips, sq, ambient);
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
        /* nx and ny give the UVs, so each index's two UV words go unread */
        list += 2;
        calculated += n;
        front = 0;
        back = 0;
        n -= 2;
        ua = a->nx * 0.5F + offset_u;
        va = a->ny * 0.5F + offset_v;
        b = &vertices[*list++];
        prefetch(b);
        ub = b->nx * 0.5F + offset_u;
        vb = b->ny * 0.5F + offset_v;
        list += 2;
        do {
            c = &vertices[*list++];
            prefetch(c);
            uc = c->nx * 0.5F + offset_u;
            vc = c->ny * 0.5F + offset_v;
            list += 2;
            area = ((a->y - b->y) * (c->x - b->x) -
                    (a->x - b->x) * (c->y - b->y)) *
                   winding;
            if (area < 0.0F) {
                if (back) {
                    EMIT_BACK(b, ub, vb, KM_VERTEXPARAM_ENDOFSTRIP);
                    drawn += ++back;
                    back = 0;
                }
                if (!front) {
                    EMIT_FRONT(a, ua, va, KM_VERTEXPARAM_NORMAL);
                    front++;
                }
                EMIT_FRONT(b, ub, vb, KM_VERTEXPARAM_NORMAL);
                front++;
            } else {
                if (front) {
                    EMIT_FRONT(b, ub, vb, KM_VERTEXPARAM_ENDOFSTRIP);
                    drawn += ++front;
                    front = 0;
                }
                if (!back) {
                    EMIT_BACK(a, ua, va, KM_VERTEXPARAM_NORMAL);
                    back++;
                }
                EMIT_BACK(b, ub, vb, KM_VERTEXPARAM_NORMAL);
                back++;
            }
            list += user;
            prefetch(list + 3);
            winding = -winding;
            a = b;
            b = c;
            ua = ub;
            va = vb;
            ub = uc;
            vb = vc;
        } while (--n);
        if (front || back) {
            ENV_POSITION(c);
            if (front) {
                diffuse = *pos++ + ambient;
                specular = *pos;
                drawn += ++front;
            } else {
                diffuse = ambient - *pos++;
                specular = -*pos;
                drawn += ++back;
            }
            ENV_OUTPUT(uc, vc, KM_VERTEXPARAM_ENDOFSTRIP);
        }
    } while (--strips);
    _nj_draw_polygon_ += drawn;
    _nj_calc_polygon_ += calculated;
    return sq;
}

/* the strips without the scroll. each vertex takes u = 0.5 * nx + 0.5 and
 * v = 0.5 * ny + 0.5. every 0.5 is the one constant at the label ?half */
Uint32 *_njCnkSimpleTextureEnvDb(Sint16 *list, NJS_CNK_SIMPLE_BUF *vertices,
                                 Uint32 strips, Uint32 *sq, Float ambient)
{
    /* clang-format off */
#pragma asm
        START_STRIPS
        ENV_HEAD
        ENV_DB_AREA
        DRAW_DB_FRONT
        DRAW_DB_BACK
        ADD         #8,R7
?advance:
        FMUL        FR5,FR14
        ADD         R6,R4
        FMUL        FR5,FR15
        MOV         R10,R9
        FADD        FR5,FR14
        DT          R8
        FADD        FR5,FR15
        FMOV        DR12,DR10
        BT/S        ?finish
        FMOV        DR14,DR12
        BRA         ?triangle
        MOV         R11,R10
?finish:
        FINISH_DB   R11,DR14,?lit_c,?last_back,?back_lit_c,?end_strip
        END_STRIPS
        STRIP_CONSTANTS
?half:
        .FDATA.S    F'0.5
?control:
        .DATA.L     __nj_control_3d_flag_
#pragma endasm
    /* clang-format on */
}
