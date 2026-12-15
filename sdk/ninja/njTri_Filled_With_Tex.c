#include <kamui.h>
#include <machine.h>
#include <ninja.h>
#include <sg_xpt.h>

/* a vertex as njDCalcPoint3DT projects it. x and y are its place on the
 * screen, and z is 1 / its depth. u and v are its texture coordinates */
typedef struct {
    Uint32 color;
    Float v, u, z, y, x;
} Projected;

#define SQ_PUT(type, value) (*(type *)--sq = (value))

/* send a vertex through the store queue at sq, and move sq past it. words 0
 * to 6 take VERTEX's arguments in reverse, cmd first. word 7 is left as it
 * is. prefetch(sq) writes the queue's 8 words out */
#define VERTEX(col, v, u, z, y, x, cmd)                                        \
    sq += 7;                                                                   \
    SQ_PUT(Uint32, col);                                                       \
    SQ_PUT(Float, v);                                                          \
    SQ_PUT(Float, u);                                                          \
    SQ_PUT(Float, z);                                                          \
    SQ_PUT(Float, y);                                                          \
    SQ_PUT(Float, x);                                                          \
    SQ_PUT(Uint32, cmd);                                                       \
    prefetch(sq);                                                              \
    sq += 8

Float *njDTextureClip3D(Projected *v, Int n, Float *sq);
Float *njDTextureNearClip3D(Projected *a, Projected *b, Projected *c,
                            Float *sq);

/* send the polygon of v's n vertices as one strip through the store queue
 * at sq. it returns the queue address after the last vertex sent. the strip
 * takes v[0], v[n - 1], v[1], v[n - 2] and so on inwards. its last vertex
 * goes twice, the second time with the command that ends the strip. n must
 * be at least 1. a positive clip sends the polygon through njDTextureClip3D
 * instead */
Float *njTri_Filled_With_Tex(Projected *v, Int n, Float *sq, Int clip)
{
    Int first = 0;
    Int last = n;
    register Int index = 0;
    register Int i = 0;
    register Uint32 cmd;
    Uint32 end;
    register Uint32 mask;
    register Float *p;

    if (clip > 0) {
        return njDTextureClip3D(v, n, sq);
    }

    cmd = KM_VERTEXPARAM_NORMAL;
    end = KM_VERTEXPARAM_ENDOFSTRIP;
    mask = 1;
    do {
        p = (Float *)&v[index];
        VERTEX(*(Uint32 *)p++, *p++, *p++, *p++, *p++, *p++, cmd);
        if (++i & mask) {
            index = --last;
        } else {
            index = ++first;
        }
        if (--n == 0) {
            cmd = end;
        }
    } while (n >= 0);
    return sq;
}

#define PROJECTED(p, cmd)                                                      \
    VERTEX((p)->color, (p)->v, (p)->u, (p)->z, (p)->y, (p)->x, cmd)
/* whether p lies beyond the near plane: its 1 / depth is positive, and below
 * the plane's */
#define VISIBLE(p) ((p)->z > 0 && (p)->z < inv_near)

/* njTri_Filled_With_Tex for a polygon with a vertex at the near plane or
 * nearer. it takes the same strip a triangle at a time. a triangle wholly
 * beyond the plane joins the current strip, or starts one. any other ends the
 * strip, and goes to njDTextureNearClip3D if a vertex of it is beyond the
 * plane. n must be at least 3 */
Float *njDTextureClip3D(Projected *v, Int n, Float *sq)
{
    Int first, last, index, i, strip, clip;
    Projected *a;
    register Projected *b, *c;
    Float inv_near;

    first = 1;
    last = n - 1;
    i = 0;
    a = v;
    index = first;
    b = &v[last];
    strip = 0;
    n -= 2;
    inv_near = 1.0F / _nj_near_clip_;

    do {
        clip = 0;
        c = &v[index];
        if (!(VISIBLE(a) && VISIBLE(b) && VISIBLE(c))) {
            clip = 1;
        }
        if (!clip) {
            if (!strip) {
                PROJECTED(a, KM_VERTEXPARAM_NORMAL);
                strip++;
            }
            PROJECTED(b, KM_VERTEXPARAM_NORMAL);
        } else {
            if (strip) {
                PROJECTED(b, KM_VERTEXPARAM_ENDOFSTRIP);
                strip = 0;
            }
            if (VISIBLE(a) || VISIBLE(b) || VISIBLE(c)) {
                sq = njDTextureNearClip3D(a, b, c, sq);
            }
        }

        i++;
        if (i & 1) {
            index = --last;
        } else {
            first = index = first + 1;
        }
        n--;
        a = b;
        b = c;
    } while (n > 0);
    if (strip) {
        PROJECTED(c, KM_VERTEXPARAM_ENDOFSTRIP);
    }
    return sq;
}

/* a vertex for the near clip. its projected position and texture coordinates
 * come first, then its position in view space and its color */
typedef struct {
    Float x, y, z, u, v;
    Float vx, vy, vz;
    Uint32 color;
} ClipVertex;

/* fill in[k], through cursor, from the projected vertex src. vz is 1 / z, and
 * vx and vy undo the projection at that depth. the words go in from the last,
 * so vz is stored before vx and vy read it */
#define PREPARE(k, src)                                                        \
    cursor += 9;                                                               \
    *(Uint32 *)--cursor = (src)->color;                                        \
    *--cursor = 1.0F / (src)->z;                                               \
    *--cursor = ((src)->y - cy) * in[k].vz * inv_y;                            \
    *--cursor = ((src)->x - cx) * in[k].vz * inv_x;                            \
    *--cursor = (src)->v;                                                      \
    *--cursor = (src)->u;                                                      \
    *--cursor = (src)->z;                                                      \
    *--cursor = (src)->y;                                                      \
    *--cursor = (src)->x;                                                      \
    cursor += 9

#define SEND(i, cmd)                                                           \
    VERTEX(out[i].color, out[i].v, out[i].u, out[i].z, out[i].y, out[i].x, cmd)

/* clip triangle a, b, c to the part beyond the near plane. send that part as
 * a strip of three or four vertices. where an edge crosses the plane, a new
 * vertex interpolates its position, texture coordinates and color */
Float *njDTextureNearClip3D(Projected *a, Projected *b, Projected *c, Float *sq)
{
    ClipVertex temp[3];
    ClipVertex *in;
    Projected out[4];
    Float *cursor;
    register Int i, j, count;
    register Float near_z, inv_near;
    register Float scale_x, cx, scale_y, cy, inv_x, inv_y;

    scale_x = _nj_screen_.dist * _nj_scr_aspect_x_;
    scale_y = _nj_screen_.dist * _nj_scr_aspect_y_;
    inv_x = 1.0F / scale_x;
    inv_y = 1.0F / scale_y;
    cx = _nj_screen_.cx;
    cy = _nj_screen_.cy;

    in = temp;
    cursor = (Float *)temp;
    PREPARE(0, a);
    PREPARE(1, b);
    PREPARE(2, c);

    count = 0;
    j = 2;
    near_z = _nj_near_clip_;
    inv_near = 1.0F / _nj_near_clip_;
    scale_x *= inv_near;
    scale_y *= inv_near;

    for (i = 0; i < 3; i++) {
        if ((temp[j].vz <= near_z) ^ (temp[i].vz <= near_z)) {
            register Float t, x, y, u, v;
            register Float a0, r0, g0, b0, a1, r1, g1, b1;
            register Float alpha, red, green, blue;
            register Uint32 c0, c1;

            t = (near_z - temp[j].vz) / (temp[i].vz - temp[j].vz);
            x = t * (temp[i].vx - temp[j].vx) + temp[j].vx;
            y = t * (temp[i].vy - temp[j].vy) + temp[j].vy;
            u = t * (temp[i].u - temp[j].u) + temp[j].u;
            v = t * (temp[i].v - temp[j].v) + temp[j].v;
            out[count].x = cx + x * scale_x;
            out[count].y = cy + y * scale_y;
            out[count].z = inv_near;
            out[count].u = u;
            out[count].v = v;

            c0 = temp[j].color;
            a0 = (Float)((c0 >> 24) & 255);
            r0 = (Float)((c0 >> 16) & 255);
            g0 = (Float)((c0 >> 8) & 255);
            b0 = (Float)(c0 & 255);
            c1 = temp[i].color;
            a1 = (Float)((c1 >> 24) & 255);
            r1 = (Float)((c1 >> 16) & 255);
            g1 = (Float)((c1 >> 8) & 255);
            b1 = (Float)(c1 & 255);
            alpha = a0 + t * (a1 - a0);
            red = r0 + t * (r1 - r0);
            green = g0 + t * (g1 - g0);
            blue = b0 + t * (b1 - b0);
            c0 = ((Uint32)alpha << 24) | ((Uint32)red << 16) |
                 ((Uint32)green << 8) | (Uint32)blue;
            out[count].color = c0;
            count++;
        }
        if (temp[i].vz > near_z) {
            out[count].x = temp[i].x;
            out[count].y = temp[i].y;
            out[count].z = temp[i].z;
            out[count].u = temp[i].u;
            out[count].v = temp[i].v;
            out[count].color = temp[i].color;
            count++;
        }
        j = i;
    }

    /* out holds the vertices in order round the clipped polygon. a strip
     * makes a triangle of each three vertices in a row. so a quad goes out
     * as out[0], out[1], out[3] and out[2] */
    /* @bug VISIBLE takes a vertex as beyond the near plane where z is below
     * 1 / _nj_near_clip_, and this loop where 1 / z is above _nj_near_clip_.
     * rounding lets the two tests disagree: with _nj_near_clip_ 33, a z one
     * float below 1 / 33 passes VISIBLE, yet its 1 / z rounds to 33. where
     * no vertex passes this loop's test, count stays 0.
     * the SENDs then send four vertices that nothing set */
    SEND(0, KM_VERTEXPARAM_NORMAL);
    SEND(1, KM_VERTEXPARAM_NORMAL);
    if (count != 3) {
        SEND(3, KM_VERTEXPARAM_NORMAL);
    }
    SEND(2, KM_VERTEXPARAM_ENDOFSTRIP);
    return sq;
}
