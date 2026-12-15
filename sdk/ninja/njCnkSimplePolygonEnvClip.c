#include "ninja/njcnksimpleenvclip.h"

Uint32 *_njCnkSimplePolygonEnvClip(Sint16 *, NJS_CNK_SIMPLE_BUF *, Uint32,
                                   Uint32 *, Float);

/* draw the strips under NJD_CONTROL_3D_ENV_UV_SCROLL, where each UV's offset is
 * 0.5 plus the scroll. _njCnkSimplePolygonEnvClip draws them without the
 * flag */
Uint32 *njCnkSimplePolygonEnvClip(Sint16 *list, NJS_CNK_SIMPLE_BUF *vertices,
                                  Uint32 strips, Uint32 *sq, Float ambient)
{
    register NJS_CNK_SIMPLE_BUF *a, *b, *c;
    register Float *pos;
    register Float x, y, ooz, u, v, diffuse, specular;
    register Int n, run, drawn, calculated, clip;
    register Uint32 user;
    register Float offset_u, offset_v, mirror, winding, area;

    if (_nj_control_3d_flag_ & NJD_CONTROL_3D_ENV_UV_SCROLL) {
        offset_u = _nj_uv_scroll_u_ + 0.5F;
        offset_v = _nj_uv_scroll_v_ + 0.5F;
    } else {
        return _njCnkSimplePolygonEnvClip(list, vertices, strips, sq, ambient);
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
        calculated += n;
        n -= 2;
        b = &vertices[*list++];
        run = 0;
        prefetch(b);
        do {
            c = &vertices[*list++];
            prefetch(c);
            clip = 0;
            if (!(a->z > 1.0F && b->z > 1.0F && c->z > 1.0F)) {
                clip = 1;
                /* a positive area, as a back face has, ends the open strip */
                area = 1.0F;
            } else {
                area = ((b->x - a->x) * (c->y - b->y) -
                        (b->y - a->y) * (c->x - b->x)) *
                       winding;
            }
            if (area < 0.0F) {
                if (!run) {
                    EMIT_ENV(a, KM_VERTEXPARAM_NORMAL);
                    run++;
                }
                EMIT_ENV(b, KM_VERTEXPARAM_NORMAL);
                run++;
            } else if (run) {
                EMIT_ENV(b, KM_VERTEXPARAM_ENDOFSTRIP);
                run++;
                drawn += run;
                run = 0;
            }
            /* this untextured strip clips with the textured environment strips'
             * near clipper, which takes its UVs from the normals */
            if (clip && (a->z > 1.0F || b->z > 1.0F || c->z > 1.0F)) {
                sq = njCnkSimpleTextureEnvNearClip(a, b, c, sq, ambient,
                                                   winding);
            }
            list += user;
            prefetch(list + 3);
            winding = -winding;
            a = b;
            b = c;
        } while (--n);
        if (run) {
            EMIT_ENV(c, KM_VERTEXPARAM_ENDOFSTRIP);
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
Uint32 *_njCnkSimplePolygonEnvClip(Sint16 *list, NJS_CNK_SIMPLE_BUF *vertices,
                                   Uint32 strips, Uint32 *sq, Float ambient)
{
    /* clang-format off */
#pragma asm
        START_STRIPS
        ENV_HEAD
        ENV_CLIP_AREA
        DRAW_FRONT
        TST         R12,R12
        CLOSE_FRONT
        ENV_CLIP_ADVANCE
        LAST_FRONT
        END_STRIPS
        ENV_CLIP_CALL
        STRIP_CONSTANTS
?half:
        .FDATA.S    F'0.5
?near_clip:
        .DATA.L     _njCnkSimpleTextureEnvNearClip
?control:
        .DATA.L     __nj_control_3d_flag_
#pragma endasm
    /* clang-format on */
}
