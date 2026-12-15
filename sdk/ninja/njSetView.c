#include <ninja.h>
#ifdef NONMATCHING
#include <machine.h>
#endif

extern NJS_VIEW *_nj_view_;

/* the view direction's turn about y is 0 where vx * vx + vz * vz is this or
 * less */
#define NO_YAW_LENGTH2_MAX 0.000001F

void njSetView(NJS_VIEW *v)
{
    Float sr, cr;
    Float horizontal, inv, horizontal_sq, sp, cp, sy, cy;
    Float *m;

    m = v->m;
    _builtin_fsca(-v->roll, &sr, &cr);
    horizontal_sq = v->vx * v->vx + v->vz * v->vz;
    horizontal = _builtin_sqrtf(horizontal_sq);
    inv = _builtin_fsrra(horizontal_sq + v->vy * v->vy);
    cp = horizontal * inv;
    sp = v->vy * inv;
    if (horizontal_sq > NO_YAW_LENGTH2_MAX) {
        inv = _builtin_fsrra(horizontal_sq);
        cy = v->vz * inv;
        sy = -(v->vx * inv);
    } else {
        cy = 1.0F;
        sy = 0.0F;
    }

    m[0] = cr * cy - sr * sp * sy;
    m[1] = sr * cy + cr * sp * sy;
    m[2] = -(cp * sy);
    m[3] = 0.0F;
    m[4] = -(sr * cp);
    m[5] = cr * cp;
    m[6] = sp;
    m[7] = 0.0F;
    m[8] = cr * sy + sr * sp * cy;
    m[9] = sr * sy - cr * sp * cy;
    m[10] = cp * cy;
    m[11] = 0.0F;
    m[12] = -(v->px * m[0]) - v->py * m[4] - v->pz * m[8];
    m[13] = -(v->px * m[1]) - v->py * m[5] - v->pz * m[9];
    m[14] = -(v->px * m[2]) - v->py * m[6] - v->pz * m[10];
    m[15] = 1.0F;
    _nj_view_ = v;
    njClearMatrix();
}
