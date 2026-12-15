#include <kamui.h>
#include <machine.h>
#include <ninja.h>
#include <sg_xpt.h>

/* a vertex as njDCalcPoint3DP projects it. x and y are its place on the
 * screen, and z is 1 / its depth */
typedef struct {
    Uint32 color;
    Float z, y, x;
} Projected;

/* an edge goes out as a strip 3 * WIRE_OFFSET pixels wide. the strip reaches
 * WIRE_OFFSET to one side of the edge, and twice that to the other */
#define WIRE_OFFSET 0.525F

#define SQ_PUT(type, value) (*(type *)--sq = (value))
/* send a vertex through the store queue, and move sq past it. words 0 to 3
 * take cmd, x, y and z, and word 6 takes col. words 4, 5 and 7 are left as
 * they are. VERTEX_FROM_WORD_7 takes sq at the vertex's word 7, and VERTEX
 * moves it there from word 0. prefetch(sq) writes the queue's 8 words out */
#define VERTEX_FROM_WORD_7(col, z, y, x, cmd)                                  \
    SQ_PUT(Uint32, col);                                                       \
    sq -= 2;                                                                   \
    SQ_PUT(Float, z);                                                          \
    SQ_PUT(Float, y);                                                          \
    SQ_PUT(Float, x);                                                          \
    SQ_PUT(Uint32, cmd);                                                       \
    prefetch(sq);                                                              \
    sq += 8
#define VERTEX(col, z, y, x, cmd)                                              \
    sq += 7;                                                                   \
    VERTEX_FROM_WORD_7(col, z, y, x, cmd)

Float *njDPolygonLineNearClip3DP(Projected *a, Projected *b, Float *sq);

/* send each edge of a polygon through the store queue at buf, as a strip of
 * four vertices. v holds the polygon's count corners as Projected records,
 * and count must be at least 1. the first edge runs from the last corner to
 * the first. it returns the queue address after the last vertex sent. an edge
 * with one end beyond the near plane and one not goes to
 * njDPolygonLineNearClip3DP. an edge with neither end beyond it is dropped.
 * clip goes unread */
Float *njTri_Wired(Float *v, Int count, Float *buf, Int clip)
{
    Float *prev, *cur, *last;
    Uint32 c0, c1;
    Float z0, y0, x0, z1, y1, x1;
    Float dx, dy, inv_length, sx, sy, wx, wy;
    Float inv_near;
    Int n;
    Float *source, *sq;

    sq = buf;
    last = v + (count - 1) * 4;
    n = count;
    prev = last;
    c0 = *(Uint32 *)last++;
    source = v;
    inv_near = 1.0F / _nj_near_clip_;
    z0 = *last++;
    y0 = *last++;
    x0 = *last++;

    do {
        cur = source;
        c1 = *(Uint32 *)source++;
        z1 = *source++;
        y1 = *source++;
        x1 = *source++;
        if (!(z1 > 0 && z1 < inv_near && z0 > 0 && z0 < inv_near)) {
            if ((z0 > 0 && z0 < inv_near) || (z1 > 0 && z1 < inv_near)) {
                sq = njDPolygonLineNearClip3DP((Projected *)prev,
                                               (Projected *)cur, sq);
            }
        } else {
            dy = y0 - y1;
            dx = x0 - x1;
            inv_length = 1.0F / _builtin_sqrtf(dx * dx + dy * dy);
            dy *= inv_length;
            dy *= WIRE_OFFSET;
            sx = dy;
            sy = dx;
            sy *= inv_length;
            sy *= WIRE_OFFSET;
            sy = -sy;
            wx = sx + sx;
            wy = sy + sy;
            VERTEX(c0, z0, y0 - sy, x0 - sx, KM_VERTEXPARAM_NORMAL);
            VERTEX(c1, z1, y1 - sy, x1 - sx, KM_VERTEXPARAM_NORMAL);
            VERTEX(c0, z0, y0 + wy, x0 + wx, KM_VERTEXPARAM_NORMAL);
            VERTEX(c1, z1, y1 + wy, x1 + wx, KM_VERTEXPARAM_ENDOFSTRIP);
        }
        prev = cur;
        c0 = c1;
        z0 = z1;
        y0 = y1;
        x0 = x1;
    } while (--n);
    return sq;
}

/* load ends 0 and 1 of the edge from a and b, with their view-space
 * positions. end 0 is the one that moves to the near plane. TO_VIEW sets clip
 * too */
#define TO_VIEW(a, b)                                                          \
    c0 = a->color;                                                             \
    vz0 = 1.0F / a->z;                                                         \
    vy0 = (a->y - cy) * vz0 * inv_y;                                           \
    vx0 = (a->x - cx) * vz0 * inv_x;                                           \
    z0 = a->z;                                                                 \
    y0 = a->y;                                                                 \
    x0 = a->x;                                                                 \
    c1 = b->color;                                                             \
    vz1 = 1.0F / b->z;                                                         \
    vy1 = (b->y - cy) * vz1 * inv_y;                                           \
    vx1 = (b->x - cx) * vz1 * inv_x;                                           \
    z1 = b->z;                                                                 \
    y1 = b->y;                                                                 \
    x1 = b->x;                                                                 \
    clip = 1

/* send edge a, b as njTri_Wired does. first its end at the near plane or nearer
 * moves along the edge onto the plane. its color moves with it. it returns the
 * queue address after the strip */
Float *njDPolygonLineNearClip3DP(Projected *a, Projected *b, Float *sq)
{
    Uint32 c0, c1;
    Float wx, wy;
    Float z0, y0, x0, z1, y1, x1;
    Float dx, dy, inv_length, sx, sy;
    Float vx0, vy0, vz0, vx1, vy1, vz1;
    register Float scale_x, scale_y, inv_x, inv_y, cx, cy;
    register Float t;
    register Float a0, r0, g0, b0, a1, r1, g1, b1;
    register Float alpha, red, green, blue;
    Int clip = 0;

    scale_x = _nj_screen_.dist * _nj_scr_aspect_x_;
    scale_y = _nj_screen_.dist * _nj_scr_aspect_y_;
    inv_x = 1.0F / scale_x;
    inv_y = 1.0F / scale_y;
    cx = _nj_screen_.cx;
    cy = _nj_screen_.cy;
    vz0 = 1.0F / a->z;
    vz1 = 1.0F / b->z;

#ifdef NONMATCHING
    /* nothing is drawn unless one end's depth is at most _nj_near_clip_ and
     * the other's is above it */
    if (vz0 <= _nj_near_clip_ && vz1 > _nj_near_clip_) {
        TO_VIEW(a, b);
    } else if (vz1 <= _nj_near_clip_ && vz0 > _nj_near_clip_) {
        TO_VIEW(b, a);
    } else {
        return sq;
    }
#else
    /* @bug an end at the near plane can have a depth of exactly
     * _nj_near_clip_, and njTri_Wired sends such an edge here. where neither
     * end's depth is below _nj_near_clip_, neither TO_VIEW runs. the strip
     * then goes out from the ends' colors and positions, c0 to x1, which
     * nothing has set */
    if (vz0 < _nj_near_clip_) {
        TO_VIEW(a, b);
    } else if (vz1 < _nj_near_clip_) {
        TO_VIEW(b, a);
    }
#endif
    if (clip) {
        register Float vy, vx;

        t = (_nj_near_clip_ - vz0) / (vz1 - vz0);
        vy = t * (vy1 - vy0) + vy0;
        vx = t * (vx1 - vx0) + vx0;
        z0 = 1.0F / _nj_near_clip_;
        scale_y = vy * scale_y;
        y0 = z0 * scale_y + cy;
        scale_x = vx * scale_x;
        x0 = z0 * scale_x + cx;

        a0 = (Float)((c0 >> 24) & 255);
        r0 = (Float)((c0 >> 16) & 255);
        g0 = (Float)((c0 >> 8) & 255);
        b0 = (Float)(c0 & 255);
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
    }

    dx = x0 - x1;
    dy = y0 - y1;
    inv_length = 1.0F / _builtin_sqrtf(dx * dx + dy * dy);
    sx = dy * inv_length * WIRE_OFFSET;
    sy = -(dx * inv_length * WIRE_OFFSET);
    wx = sx + sx;
    wy = sy + sy;
    VERTEX(c0, z0, y0 - sy, x0 - sx, KM_VERTEXPARAM_NORMAL);
    VERTEX(c1, z1, y1 - sy, x1 - sx, KM_VERTEXPARAM_NORMAL);
    VERTEX(c0, z0, wy + y0, wx + x0, KM_VERTEXPARAM_NORMAL);
    sq += 7;
    wy += y1;
    wx += x1;
    VERTEX_FROM_WORD_7(c1, z1, wy, wx, KM_VERTEXPARAM_ENDOFSTRIP);
    return sq;
}
