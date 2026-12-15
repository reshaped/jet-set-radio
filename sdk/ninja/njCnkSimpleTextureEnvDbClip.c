#define NJCNK_ENV_TEXTURE
#include "ninja/njcnksimpleenvdbclip.h"

Uint32 *_njCnkSimpleTextureEnvDbClip(Sint16 *, NJS_CNK_SIMPLE_BUF *, Uint32,
                                     Uint32 *, Float);

/* draw the strips under NJD_CONTROL_3D_ENV_UV_SCROLL, where each UV's offset is
 * 0.5 plus the scroll. _njCnkSimpleTextureEnvDbClip draws them without the
 * flag */
Uint32 *njCnkSimpleTextureEnvDbClip(Sint16 *list, NJS_CNK_SIMPLE_BUF *vertices,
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
        return _njCnkSimpleTextureEnvDbClip(list, vertices, strips, sq,
                                            ambient);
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
        front = 0;
        calculated += n;
        n -= 2;
        back = 0;
        ua = a->nx * 0.5F + offset_u;
        va = a->ny * 0.5F + offset_v;
        b = &vertices[*list++];
        prefetch(b);
        list += 2;
        ub = b->nx * 0.5F + offset_u;
        vb = b->ny * 0.5F + offset_v;
        do {
            c = &vertices[*list++];
            prefetch(c);
            list += 2;
            uc = c->nx * 0.5F + offset_u;
            vc = c->ny * 0.5F + offset_v;
            if (!(a->z < 1.0F || b->z < 1.0F || c->z < 1.0F)) {
                area = ((a->y - b->y) * (c->x - b->x) -
                        (a->x - b->x) * (c->y - b->y)) *
                       winding;
                if (area < 0.0F) {
                    if (back) {
                        EMIT_BACK(b, ub, vb, KM_VERTEXPARAM_ENDOFSTRIP);
                        back++;
                        drawn += back;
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
                        front++;
                        drawn += front;
                        front = 0;
                    }
                    if (!back) {
                        EMIT_BACK(a, ua, va, KM_VERTEXPARAM_NORMAL);
                        back++;
                    }
                    EMIT_BACK(b, ub, vb, KM_VERTEXPARAM_NORMAL);
                    back++;
                }
            } else {
                if (back) {
                    EMIT_BACK(b, ub, vb, KM_VERTEXPARAM_ENDOFSTRIP);
                    back++;
                    drawn += back;
                    back = 0;
                }
                if (front) {
                    EMIT_FRONT(b, ub, vb, KM_VERTEXPARAM_ENDOFSTRIP);
                    front++;
                    drawn += front;
                    front = 0;
                }
                if (a->z > 1.0F || b->z > 1.0F || c->z > 1.0F) {
                    sq = njCnkSimpleTextureEnvDbNearClip(a, b, c, sq, ambient,
                                                         winding);
                }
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
                front++;
                drawn += front;
            } else {
                diffuse = ambient - *pos++;
                specular = -*pos;
                back++;
                drawn += back;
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
Uint32 *_njCnkSimpleTextureEnvDbClip(Sint16 *list, NJS_CNK_SIMPLE_BUF *vertices,
                                     Uint32 strips, Uint32 *sq, Float ambient)
{
    /* clang-format off */
#pragma asm
        START_STRIPS
        ENV_HEAD
        ENV_DB_CLIP_AREA
        DRAW_DB_FRONT
?clip:
        BRA         ?flush
        NOP
        DRAW_DB_BACK
        BRA         ?advance
        ADD         #8,R7
        ENV_DB_FLUSH
        ENV_DB_ADVANCE
        END_STRIPS
        STRIP_CONSTANTS
?half:
        .FDATA.S    F'0.5
?near_clip:
        .DATA.L     _njCnkSimpleTextureEnvDbNearClip
?control:
        .DATA.L     __nj_control_3d_flag_
#pragma endasm
    /* clang-format on */
}
