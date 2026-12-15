#include <machine.h>
#include <ninja.h>
#include <sg_xpt.h>

/* njSetCamera builds a camera's view matrix here. njRollCameraInterest
 * overwrites it with its turn */
extern NJS_MATRIX _nj_camera_matrix_;

/* the view direction's turn about y is 0 where vx * vx + vz * vz is this or
 * less */
#define NO_YAW_LENGTH2_MAX 1.0e-6F

void njSetCamera(NJS_CAMERA *c)
{
    Float *m;
    /* the sines and cosines of the view matrix's turns about z, x and y */
    Float sin_z;
    Float cos_z;
    Float xz_length2;
    Float xz_length;
    Float inv_length;
    Float cos_x;
    Float sin_x;
    Float inv_xz_length;
    Float cos_y;
    Float sin_y;
    Float *base;

    m = _nj_camera_matrix_;
    fsca(-c->roll, &sin_z, &cos_z);
    xz_length2 = (c->vx * c->vx) + (c->vz * c->vz);
    xz_length = _builtin_sqrtf(xz_length2);
    inv_length = fsrra(xz_length2 + (c->vy * c->vy));
    cos_x = xz_length * inv_length;
    sin_x = c->vy * inv_length;
    if (xz_length2 > NO_YAW_LENGTH2_MAX) {
        inv_xz_length = fsrra(xz_length2);
        cos_y = c->vz * inv_xz_length;
        sin_y = -c->vx * inv_xz_length;
    } else {
        cos_y = 1.0F;
        sin_y = 0.0F;
    }
    /* m's rows 0 to 2 turn a point about y first, then x, then z */
    m[0] = (cos_z * cos_y) - (sin_z * sin_x * sin_y);
    m[1] = (sin_z * cos_y) + (cos_z * sin_x * sin_y);
    m[2] = -cos_x * sin_y;
    m[3] = 0.0F;
    m[4] = -sin_z * cos_x;
    m[5] = cos_z * cos_x;
    m[6] = sin_x;
    m[7] = 0.0F;
    m[8] = (cos_z * sin_y) + (sin_z * sin_x * cos_y);
    m[9] = (sin_z * sin_y) - (cos_z * sin_x * cos_y);
    m[10] = cos_x * cos_y;
    m[11] = 0.0F;
    /* m's row 3 moves c's position to the origin before the turns */
    m[12] = (-c->px * m[0]) - (c->py * m[4]) - (c->pz * m[8]);
    m[13] = (-c->px * m[1]) - (c->py * m[5]) - (c->pz * m[9]);
    m[14] = (-c->px * m[2]) - (c->py * m[6]) - (c->pz * m[10]);
    m[15] = 1.0F;
    _nj_current_matrix_ptr_ = _nj_base_matrix_ptr_;
    _nj_stack_size_ = 1;
    base = *_nj_base_matrix_ptr_;
    base[0] = -m[0];
    base[1] = -m[1];
    base[2] = m[2];
    base[3] = 0.0F;
    base[4] = -m[4];
    base[5] = -m[5];
    base[6] = m[6];
    base[7] = 0.0F;
    base[8] = -m[8];
    base[9] = -m[9];
    base[10] = m[10];
    base[11] = 0.0F;
    base[12] = -m[12];
    base[13] = -m[13];
    base[14] = m[14];
    base[15] = 1.0F;
    njMemCopy4(_nj_view_matrix_, *_nj_base_matrix_ptr_,
               sizeof(NJS_MATRIX) / sizeof(Sint32));
    _nj_screen_.dist =
        _nj_screen_.w / _nj_scr_aspect_x_ / (njTan(c->ang / 2) * 2.0F);
    _nj_near_clip_ = -c->n_clip;
    _nj_far_clip_ = -c->f_clip;
    ld_ext((Float(*)[4]) * _nj_base_matrix_ptr_);
}
