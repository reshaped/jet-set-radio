/* Ninja matrix stack, camera/projection math, splines, and OBB collision. */
#if defined(DREAMCAST) || defined(NINJA_DC_HOST_TEST)
#include "ninja_pvr.h"
#include <sg_xpt.h>
#include <ninja.h>
#include <ninja_zam.h>

/* Matrix stack & view transform globals. */
NJS_MATRIX *_nj_current_matrix_ptr_ = NULL;
NJS_MATRIX *_nj_base_matrix_ptr_ = NULL;
Int _nj_max_stack_size_ = 0;
Int _nj_stack_size_ = 0;
Int _nj_matrix_flag_ = 0;
uint32_t ninja_view_epoch = 1U;
int32_t ninja_unit_depth = 0;

NJS_MATRIX _nj_unit_matrix_ __attribute__((aligned(32))) = {
    1.0F, 0.0F, 0.0F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F,
    0.0F, 0.0F, 1.0F, 0.0F, 0.0F, 0.0F, 0.0F, 1.0F,
};
NJS_MATRIX _nj_view_matrix_ __attribute__((aligned(32)));
static NJS_MATRIX s_base_view_matrix __attribute__((aligned(32))) = {
    -1.0F, 0.0F, 0.0F, 0.0F, 0.0F, -1.0F, 0.0F, 0.0F,
    0.0F,  0.0F, 1.0F, 0.0F, 0.0F, 0.0F,  0.0F, 1.0F,
};

static inline void note_current_matrix_mutation(void)
{
    if (_nj_stack_size_ <= 1 && ninja_unit_depth == 0) {
        ninja_view_epoch++;
    }
}

static inline float fast_sqrt(float x)
{
    return (x <= 0.0F) ? 0.0F : shz_sqrtf_fsrra(x);
}

static inline float fast_inv_sqrt(float x)
{
    return (x <= 0.0F) ? 0.0F : shz_inv_sqrtf_fsrra(x);
}

void njInitMatrix(NJS_MATRIX *m, Sint32 n, Int flag)
{
    _nj_stack_size_ = 1;
    _nj_max_stack_size_ = n;
    _nj_matrix_flag_ = flag;
    _nj_base_matrix_ptr_ = m;
    _nj_current_matrix_ptr_ = m;
    ninja_view_epoch++;
    ninja_unit_depth = 0;

    shz_xmtrx_init_diagonal(-1.0F, -1.0F, 1.0F, 1.0F);
    shz_xmtrx_store_4x4((shz_mat4x4_t *)&s_base_view_matrix);
    shz_xmtrx_store_4x4((shz_mat4x4_t *)&_nj_view_matrix_);
    if (m) {
        shz_xmtrx_store_unaligned_4x4(*m);
    }
}

void njClearMatrix(void)
{
    _nj_stack_size_ = 1;
    _nj_current_matrix_ptr_ = _nj_base_matrix_ptr_;
    ninja_view_epoch++;
    ninja_unit_depth = 0;
    shz_xmtrx_load_4x4((const shz_mat4x4_t *)&s_base_view_matrix);
    if (_nj_base_matrix_ptr_) {
        shz_xmtrx_store_unaligned_4x4(*_nj_base_matrix_ptr_);
    }
    shz_xmtrx_store_4x4((shz_mat4x4_t *)&_nj_view_matrix_);
}

void(njUnitMatrix)(NJS_MATRIX *m)
{
    if (!m) {
        shz_xmtrx_init_identity();
        if (ninja_unit_depth == 0) {
            ninja_unit_depth = _nj_stack_size_;
        }
    } else {
        zam_copy_matrix(m, &_nj_unit_matrix_);
    }
}

Bool(njPushMatrixEx)(void)
{
    return zam_njPushMatrixEx();
}

Bool(njPopMatrixEx)(void)
{
    Bool ok = zam_njPopMatrixEx();
    if (ninja_unit_depth != 0 && _nj_stack_size_ < ninja_unit_depth) {
        ninja_unit_depth = 0;
    }
    return ok;
}

Bool(njPushMatrix)(NJS_MATRIX *m)
{
    Bool ok = zam_njPushMatrix(m);
    if (m && ok && ninja_unit_depth == 0) {
        ninja_unit_depth = _nj_stack_size_;
    }
    return ok;
}

Bool(njPopMatrix)(Uint32 n)
{
    Bool ok = zam_njPopMatrix(n);
    if (ninja_unit_depth != 0 && _nj_stack_size_ < ninja_unit_depth) {
        ninja_unit_depth = 0;
    }
    return ok;
}

void(njSetMatrix)(NJS_MATRIX *md, NJS_MATRIX *ms)
{
    if (!md) {
        shz_xmtrx_load_unaligned_4x4(*ms);
        if (_nj_stack_size_ <= 1) {
            ninja_view_epoch++;
            ninja_unit_depth = 0;
        } else if (ninja_unit_depth == 0) {
            ninja_unit_depth = _nj_stack_size_;
        }
    } else {
        zam_copy_matrix(md, ms);
    }
}

void(njMultiMatrix)(NJS_MATRIX *md, NJS_MATRIX *ms)
{
    if (!md) {
        shz_xmtrx_apply_unaligned_4x4(*ms);
        note_current_matrix_mutation();
    } else {
        shz_mat4x4_t saved;
        shz_xmtrx_store_4x4(&saved);
        shz_xmtrx_load_unaligned_4x4(*md);
        shz_xmtrx_apply_unaligned_4x4(*ms);
        shz_xmtrx_store_unaligned_4x4(*md);
        shz_xmtrx_load_4x4(&saved);
    }
}

void(njTranslate)(NJS_MATRIX *m, Float x, Float y, Float z)
{
    if (!m) {
        shz_xmtrx_translate(x, y, z);
        note_current_matrix_mutation();
    } else {
        Float *a = *m;
        a[12] += a[0] * x + a[4] * y + a[8] * z;
        a[13] += a[1] * x + a[5] * y + a[9] * z;
        a[14] += a[2] * x + a[6] * y + a[10] * z;
    }
}

void(njScale)(NJS_MATRIX *m, Float sx, Float sy, Float sz)
{
    if (!m) {
        shz_xmtrx_scale(sx, sy, sz);
        note_current_matrix_mutation();
    } else {
        Float *a = *m;
        a[0] *= sx;
        a[1] *= sx;
        a[2] *= sx;
        a[4] *= sy;
        a[5] *= sy;
        a[6] *= sy;
        a[8] *= sz;
        a[9] *= sz;
        a[10] *= sz;
    }
}

void(njRotateX)(NJS_MATRIX *m, Angle ang)
{
    if (!m) {
        shz_xmtrx_rotate_x_u16((uint16_t)ang);
        note_current_matrix_mutation();
    } else {
        zam_rotate_memory(m, ang, 0, 0, ZAM_XYZ);
    }
}

void(njRotateY)(NJS_MATRIX *m, Angle ang)
{
    if (!m) {
        shz_xmtrx_rotate_y_u16((uint16_t)ang);
        note_current_matrix_mutation();
    } else {
        zam_rotate_memory(m, 0, ang, 0, ZAM_XYZ);
    }
}

void(njRotateZ)(NJS_MATRIX *m, Angle ang)
{
    if (!m) {
        shz_xmtrx_rotate_z_u16((uint16_t)ang);
        note_current_matrix_mutation();
    } else {
        zam_rotate_memory(m, 0, 0, ang, ZAM_XYZ);
    }
}

void(njRotateXYZ)(NJS_MATRIX *m, Angle angx, Angle angy, Angle angz)
{
    if (!m) {
        zam_rotate_current((uint16_t)angx, (uint16_t)angy, (uint16_t)angz,
                           ZAM_XYZ);
        note_current_matrix_mutation();
    } else {
        zam_rotate_memory(m, angx, angy, angz, ZAM_XYZ);
    }
}

void(njRotateZXY)(NJS_MATRIX *m, Angle angx, Angle angy, Angle angz)
{
    if (!m) {
        zam_rotate_current((uint16_t)angx, (uint16_t)angy, (uint16_t)angz,
                           ZAM_ZXY);
        note_current_matrix_mutation();
    } else {
        zam_rotate_memory(m, angx, angy, angz, ZAM_ZXY);
    }
}

Bool njInvertMatrix(NJS_MATRIX *m)
{
    SHZ_ALIGNAS(32) shz_mat4x4_t keep;
    SHZ_ALIGNAS(32) shz_mat4x4_t inverse;

    if (m) {
        shz_memcpy4(&keep, m, sizeof(keep));
    } else {
        shz_xmtrx_store_4x4(&keep);
    }

    if (shz_mat4x4_determinant(&keep) == 0.0F) {
        for (unsigned i = 0; i < 16U; ++i) {
            inverse.elem[i] = 3.4e38F;
        }
        if (m) {
            shz_memcpy4(m, &inverse, sizeof(inverse));
        } else {
            shz_xmtrx_load_4x4(&inverse);
            if (_nj_stack_size_ <= 1) {
                ninja_view_epoch++;
            } else if (ninja_unit_depth == 0) {
                ninja_unit_depth = _nj_stack_size_;
            }
        }
        return FALSE;
    }

    shz_mat4x4_inverse(&keep, &inverse);
    if (m) {
        shz_memcpy4(m, &inverse, sizeof(inverse));
    } else {
        shz_xmtrx_load_4x4(&inverse);
        if (_nj_stack_size_ <= 1) {
            ninja_view_epoch++;
        } else if (ninja_unit_depth == 0) {
            ninja_unit_depth = _nj_stack_size_;
        }
    }
    return TRUE;
}

void njMirror(NJS_MATRIX *m, NJS_PLANE *pl)
{
    NJS_MATRIX refl;
    float nx = pl->vx, ny = pl->vy, nz = pl->vz;
    float two_pn = 2.0F * (pl->px * nx + pl->py * ny + pl->pz * nz);

    refl[0] = 1.0F - 2.0F * nx * nx;
    refl[1] = -2.0F * nx * ny;
    refl[2] = -2.0F * nx * nz;
    refl[3] = 0.0F;

    refl[4] = -2.0F * ny * nx;
    refl[5] = 1.0F - 2.0F * ny * ny;
    refl[6] = -2.0F * ny * nz;
    refl[7] = 0.0F;

    refl[8] = -2.0F * nz * nx;
    refl[9] = -2.0F * nz * ny;
    refl[10] = 1.0F - 2.0F * nz * nz;
    refl[11] = 0.0F;

    refl[12] = two_pn * nx;
    refl[13] = two_pn * ny;
    refl[14] = two_pn * nz;
    refl[15] = 1.0F;

    (njMultiMatrix)(m, &refl);
}

void(njCalcPoint)(NJS_MATRIX *m, NJS_POINT3 *ps, NJS_POINT3 *pd)
{
    if (!m) {
        zam_store_vec3(pd, shz_xmtrx_transform_point3(zam_load_vec3(ps)));
    } else {
        shz_vec4_t v = shz_vec4_init(ps->x, ps->y, ps->z, 1.0F);
        zam_store_vec3(pd, zam_transform(m, v).xyz);
    }
}

void(njCalcVector)(NJS_MATRIX *m, NJS_VECTOR *vs, NJS_VECTOR *vd)
{
    shz_vec3_t out = m ? zam_transform_vec3(m, zam_load_vec3(vs))
                       : shz_xmtrx_transform_vec3(zam_load_vec3(vs));
    if (_nj_matrix_flag_) {
        out = shz_vec3_normalize_safe(out);
    }
    zam_store_vec3(vd, out);
}

void njCalcPoints(NJS_MATRIX *m, NJS_POINT3 *ps, NJS_POINT3 *pd, Int num)
{
    if (num <= 0) {
        return;
    }
    if (m) {
        if (num >= 4) {
            shz_mat4x4_t saved;
            shz_xmtrx_store_4x4(&saved);
            shz_xmtrx_load_unaligned_4x4(*m);
            zam_xmtrx_transform_points(&ps->x, sizeof(*ps), &pd->x, sizeof(*pd),
                                       (uint32_t)num);
            shz_xmtrx_load_4x4(&saved);
            return;
        }
        for (Int i = 0; i < num; ++i) {
            shz_vec4_t v = shz_vec4_init(ps[i].x, ps[i].y, ps[i].z, 1.0F);
            zam_store_vec3(&pd[i], zam_transform(m, v).xyz);
        }
    } else {
        zam_xmtrx_transform_points(&ps->x, sizeof(*ps), &pd->x, sizeof(*pd),
                                   (uint32_t)num);
    }
}

void njCalcVectors(NJS_MATRIX *m, NJS_VECTOR *vs, NJS_VECTOR *vd, Int num)
{
    if (num <= 0) {
        return;
    }
    Int norm = _nj_matrix_flag_;
    if (m) {
        if (!norm && num >= 4) {
            shz_mat4x4_t saved;
            shz_xmtrx_store_4x4(&saved);
            shz_xmtrx_load_unaligned_4x4(*m);
            zam_xmtrx_transform_vectors(&vs->x, sizeof(*vs), &vd->x,
                                        sizeof(*vd), (uint32_t)num);
            shz_xmtrx_load_4x4(&saved);
            return;
        }
        for (Int i = 0; i < num; ++i) {
            shz_vec3_t out = zam_transform_vec3(m, zam_load_vec3(&vs[i]));
            if (norm) {
                out = shz_vec3_normalize_safe(out);
            }
            zam_store_vec3(&vd[i], out);
        }
    } else if (!norm) {
        zam_xmtrx_transform_vectors(&vs->x, sizeof(*vs), &vd->x, sizeof(*vd),
                                    (uint32_t)num);
    } else {
        for (Int i = 0; i < num; ++i) {
            shz_vec3_t out = shz_xmtrx_transform_vec3(zam_load_vec3(&vs[i]));
            zam_store_vec3(&vd[i], shz_vec3_normalize_safe(out));
        }
    }
}

/* =========================================================================
 * Screen, View, and Camera Transforms
 * ========================================================================= */

void njSetScreen(NJS_SCREEN *s)
{
    _nj_screen_.dist = s->dist;
    _nj_screen_.cx = s->cx;
    _nj_screen_.cy = s->cy;
    ninja_view_epoch++;
}

void njSetAspect(Float ax, Float ay)
{
    _nj_scr_aspect_x_ = ax;
    _nj_scr_aspect_y_ = ay;
    ninja_view_epoch++;
}

void njSetPerspective(Angle ang)
{
    shz_sincos_t sc = shz_sincosu16((uint16_t)(ang / 2));
    float t = shz_sincos_tanf(sc);
    _nj_screen_.dist = _nj_screen_.w / (t + t);
    ninja_view_epoch++;
}

static inline float project_axis(float coord, float inv_z, float aspect,
                                 float center)
{
    float off = shz_opaquef(_nj_screen_.dist * coord);
    off = shz_opaquef(off * inv_z);
    return center + shz_opaquef(off * aspect);
}

void njProjectScreen(NJS_MATRIX *m, NJS_POINT3 *p3, NJS_POINT2 *p2)
{
    shz_vec3_t view =
        m ? zam_transform(m, shz_vec4_init(p3->x, p3->y, p3->z, 1.0F)).xyz
          : shz_xmtrx_transform_point3(zam_load_vec3(p3));
    float inv_z = 1.0F / view.z;
    p2->x = project_axis(view.x, inv_z, _nj_scr_aspect_x_, _nj_screen_.cx);
    p2->y = project_axis(view.y, inv_z, _nj_scr_aspect_y_, _nj_screen_.cy);
}

void njInitView(NJS_VIEW *v)
{
    __builtin_memset(v, 0, sizeof(*v));
    zam_copy_matrix(&v->m, &_nj_unit_matrix_);
    v->vz = -1.0F;
    v->avz = -1.0F;
}

static void build_look_matrix(Float m[16], float px, float py, float pz,
                              float vx, float vy, float vz, Angle roll)
{
    float len2 = vx * vx + vy * vy + vz * vz;
    if (len2 <= 1.0e-12F) {
        vx = 0.0F;
        vy = 0.0F;
        vz = -1.0F;
    } else {
        float inv_len = fast_inv_sqrt(len2);
        vx *= inv_len;
        vy *= inv_len;
        vz *= inv_len;
    }

    shz_sincos_t rz = shz_sincosu16((uint16_t)(-roll));
    float sr = rz.sin, cr = rz.cos;
    float xz2 = vx * vx + vz * vz;
    float cp = 0.0F;
    float sp = vy;
    float cy = 1.0F, sy = 0.0F;
    if (xz2 > 1.0e-6F) {
        float inv_xz = fast_inv_sqrt(xz2);
        cp = xz2 * inv_xz;
        cy = vz * inv_xz;
        sy = -(vx * inv_xz);
    } else if (xz2 > 0.0F) {
        cp = fast_sqrt(xz2);
    }

    m[0] = cr * cy - sr * sp * sy;
    m[1] = sr * cy + cr * sp * sy;
    m[2] = -cp * sy;
    m[3] = 0.0F;

    m[4] = -sr * cp;
    m[5] = cr * cp;
    m[6] = sp;
    m[7] = 0.0F;

    m[8] = cr * sy + sr * sp * cy;
    m[9] = sr * sy - cr * sp * cy;
    m[10] = cp * cy;
    m[11] = 0.0F;

    m[12] = -px * m[0] - py * m[4] - pz * m[8];
    m[13] = -px * m[1] - py * m[5] - pz * m[9];
    m[14] = -px * m[2] - py * m[6] - pz * m[10];
    m[15] = 1.0F;
}

static void store_view_from_look(NJS_MATRIX *dst, const Float cam[16])
{
    Float *view = *dst;
    view[0] = -cam[0];
    view[1] = -cam[1];
    view[2] = cam[2];
    view[3] = 0.0F;
    view[4] = -cam[4];
    view[5] = -cam[5];
    view[6] = cam[6];
    view[7] = 0.0F;
    view[8] = -cam[8];
    view[9] = -cam[9];
    view[10] = cam[10];
    view[11] = 0.0F;
    view[12] = -cam[12];
    view[13] = -cam[13];
    view[14] = cam[14];
    view[15] = 1.0F;
}

void njSetView(NJS_VIEW *v)
{
    build_look_matrix(v->m, v->px, v->py, v->pz, v->vx, v->vy, v->vz, v->roll);
    store_view_from_look(&s_base_view_matrix, v->m);
    njClearMatrix();
}

void njInitCamera(NJS_CAMERA *c)
{
    __builtin_memset(c, 0, sizeof(*c));
    c->vz = -1.0F;
    c->ang = 0x2aaa;
    c->n_clip = -1.0F;
    c->f_clip = -60000.0F;
    c->lx.x = 1.0F;
    c->ly.y = 1.0F;
}

void njSetCamera(NJS_CAMERA *c)
{
    NJS_MATRIX cam;
    build_look_matrix(cam, c->px, c->py, c->pz, c->vx, c->vy, c->vz, c->roll);

    _nj_current_matrix_ptr_ = _nj_base_matrix_ptr_;
    _nj_stack_size_ = 1;

    NJS_MATRIX view;
    store_view_from_look(&view, cam);
    zam_copy_matrix(&s_base_view_matrix, &view);

    if (_nj_base_matrix_ptr_) {
        zam_copy_matrix(_nj_base_matrix_ptr_, &view);
    }
    zam_copy_matrix(&_nj_view_matrix_, &view);

    shz_sincos_t sc = shz_sincosu16((uint16_t)(c->ang / 2));
    _nj_screen_.dist =
        _nj_screen_.w / _nj_scr_aspect_x_ / (shz_sincos_tanf(sc) * 2.0F);
    _nj_near_clip_ = -c->n_clip;
    _nj_far_clip_ = -c->f_clip;
    ninja_view_epoch++;
    ninja_unit_depth = 0;
    shz_xmtrx_load_unaligned_4x4(view);
}

void njSetCameraAngle(NJS_CAMERA *c, Angle ang)
{
    c->ang = ang;
}

void njSetCameraDepth(NJS_CAMERA *c, Float n, Float f)
{
    if (n > -1.0F) {
        n = -1.0F;
    }
    if (n < -65535.0F) {
        n = -65535.0F;
    }
    if (f > -1.0F) {
        f = -1.0F;
    }
    if (f < -65535.0F) {
        f = -65535.0F;
    }
    c->n_clip = n;
    c->f_clip = f;
}

void njTranslateCameraPosition(NJS_CAMERA *c, Float x, Float y, Float z)
{
    c->px += x;
    c->py += y;
    c->pz += z;
}

void njPointCameraInterest(NJS_CAMERA *c, Float x, Float y, Float z)
{
    float dx = x - c->px;
    float dy = y - c->py;
    float dz = z - c->pz;
    float len2 = dx * dx + dy * dy + dz * dz;
    if (len2 > 1.0e-12F) {
        float inv_d = fast_inv_sqrt(len2);
        c->vx = dx * inv_d;
        c->vy = dy * inv_d;
        c->vz = dz * inv_d;
    } else if (c->vx * c->vx + c->vy * c->vy + c->vz * c->vz <= 1.0e-12F) {
        c->vx = 0.0F;
        c->vy = 0.0F;
        c->vz = -1.0F;
    }

    NJS_MATRIX cam;
    build_look_matrix(cam, 0.0F, 0.0F, 0.0F, c->vx, c->vy, c->vz, c->roll);
    c->lx.x = -cam[0];
    c->lx.y = -cam[4];
    c->lx.z = -cam[8];
    c->ly.x = cam[1];
    c->ly.y = cam[5];
    c->ly.z = cam[9];
}

typedef struct {
    Uint32 keyframe;
    Angle key;
} CamKeyA1;

static uint32_t find_key_vec(const NJS_MKEY_F *keys, uint32_t nb, uint32_t fr)
{
    uint32_t lo = 0U, hi = nb;
    while (hi - lo > 1U) {
        uint32_t mid = (lo + hi) >> 1;
        if (fr >= keys[mid].keyframe) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    return lo;
}

static uint32_t find_key_ang(const CamKeyA1 *keys, uint32_t nb, uint32_t fr)
{
    uint32_t lo = 0U, hi = nb;
    while (hi - lo > 1U) {
        uint32_t mid = (lo + hi) >> 1;
        if (fr >= keys[mid].keyframe) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    return lo;
}

static float cam_key_span(uint32_t k0_frame, uint32_t k1_frame,
                          uint32_t nb_frame)
{
    int32_t diff = (int32_t)(k1_frame - k0_frame);
    if (diff > 0) {
        return (float)diff;
    }
    int32_t wrap = (int32_t)nb_frame - (int32_t)k0_frame + (int32_t)k1_frame;
    return (wrap > 0) ? (float)wrap : 1.0F;
}

static void sample_cam_vec_linear(const NJS_MKEY_F *keys, uint32_t idx,
                                  uint32_t nb, uint32_t nb_frame, float frame,
                                  float out[3])
{
    uint32_t next = (idx + 1U == nb) ? 0U : (idx + 1U);
    const NJS_MKEY_F *k0 = &keys[idx];
    const NJS_MKEY_F *k1 = &keys[next];
    float span = cam_key_span(k0->keyframe, k1->keyframe, nb_frame);
    float t = (frame - (float)k0->keyframe) / span;
    float s = 1.0F - t;
    out[0] = k0->key[0] * s + k1->key[0] * t;
    out[1] = k0->key[1] * s + k1->key[1] * t;
    out[2] = k0->key[2] * s + k1->key[2] * t;
}

static void sample_cam_vec_spline(const NJS_MKEY_F *keys, uint32_t idx,
                                  uint32_t nb, uint32_t nb_frame, float frame,
                                  float out[3])
{
    uint32_t prev = (idx == 0U) ? (nb - 1U) : (idx - 1U);
    uint32_t next = (idx + 1U == nb) ? 0U : (idx + 1U);
    uint32_t after = (next + 1U == nb) ? 0U : (next + 1U);
    const NJS_MKEY_F *kb = &keys[prev];
    const NJS_MKEY_F *k0 = &keys[idx];
    const NJS_MKEY_F *k1 = &keys[next];
    const NJS_MKEY_F *ka = &keys[after];
    float span = cam_key_span(k0->keyframe, k1->keyframe, nb_frame);
    float t = (frame - (float)k0->keyframe) / span;
    float t2 = t * t;
    float t3 = t2 * t;
    float w0 = (2.0F * t2 - t - t3) * 0.5F;
    float w1 = 1.5F * t3 - 2.5F * t2 + 1.0F;
    float w2 = 0.5F * t - 1.5F * t3 + 2.0F * t2;
    float w3 = (t3 - t2) * 0.5F;
    for (unsigned c = 0; c < 3U; ++c) {
        out[c] = w0 * kb->key[c] + w1 * k0->key[c] + w2 * k1->key[c] +
                 w3 * ka->key[c];
    }
}

static Angle sample_cam_ang(const CamKeyA1 *keys, uint32_t idx, uint32_t nb,
                            uint32_t nb_frame, float frame)
{
    uint32_t next = (idx + 1U == nb) ? 0U : (idx + 1U);
    const CamKeyA1 *k0 = &keys[idx];
    const CamKeyA1 *k1 = &keys[next];
    float span = cam_key_span(k0->keyframe, k1->keyframe, nb_frame);
    float t = (frame - (float)k0->keyframe) / span;
    float s = 1.0F - t;
    return (Angle)((float)k0->key * s + (float)k1->key * t);
}

void njCameraMotion(NJS_CAMERA *camera, NJS_MOTION *motion, Float frame)
{
    if (!camera || !motion || !motion->mdata || motion->nbFrame == 0U ||
        !(frame >= 0.0F) || frame >= (Float)motion->nbFrame) {
        return;
    }

    uint16_t mtype = motion->type;
    uint16_t fn_count = motion->inp_fn & ~NJD_MTYPE_MASK;
    bool spline = (motion->inp_fn & NJD_MTYPE_MASK) > 0U;

    void **p = NULL;
    Uint32 *nb = NULL;
    switch (fn_count) {
    case 1U:
        p = ((NJS_MDATA1 *)motion->mdata)->p;
        nb = ((NJS_MDATA1 *)motion->mdata)->nb;
        break;
    case 2U:
        p = ((NJS_MDATA2 *)motion->mdata)->p;
        nb = ((NJS_MDATA2 *)motion->mdata)->nb;
        break;
    case 3U:
        p = ((NJS_MDATA3 *)motion->mdata)->p;
        nb = ((NJS_MDATA3 *)motion->mdata)->nb;
        break;
    case 4U:
        p = ((NJS_MDATA4 *)motion->mdata)->p;
        nb = ((NJS_MDATA4 *)motion->mdata)->nb;
        break;
    default:
        return;
    }

    NJS_CAMERA cam = *camera;
    uint32_t fr_i = (uint32_t)frame;
    uint32_t nb_frame = motion->nbFrame;
    uint32_t fidx = 0U;

    if (mtype & NJD_MTYPE_POS_0) {
        if (fidx >= fn_count) {
            return;
        }
        const NJS_MKEY_F *keys = (const NJS_MKEY_F *)p[fidx];
        if (keys && nb[fidx]) {
            float v[3];
            uint32_t lo = find_key_vec(keys, nb[fidx], fr_i);
            if (spline) {
                sample_cam_vec_spline(keys, lo, nb[fidx], nb_frame, frame, v);
            } else {
                sample_cam_vec_linear(keys, lo, nb[fidx], nb_frame, frame, v);
            }
            cam.px = v[0];
            cam.py = v[1];
            cam.pz = v[2];
        }
        fidx++;
    }
    if (mtype & NJD_MTYPE_ANG_1) {
        fidx++;
    }
    if (mtype & NJD_MTYPE_SCL_2) {
        fidx++;
    }
    if (mtype & NJD_MTYPE_TARGET_3) {
        if (fidx >= fn_count) {
            return;
        }
        const NJS_MKEY_F *keys = (const NJS_MKEY_F *)p[fidx];
        if (keys && nb[fidx]) {
            float v[3];
            uint32_t lo = find_key_vec(keys, nb[fidx], fr_i);
            sample_cam_vec_linear(keys, lo, nb[fidx], nb_frame, frame, v);
            cam.vx = v[0] - cam.px;
            cam.vy = v[1] - cam.py;
            cam.vz = v[2] - cam.pz;
            if (cam.vx * cam.vx + cam.vy * cam.vy + cam.vz * cam.vz <=
                1.0e-12F) {
                cam.vx = 0.0F;
                cam.vy = 0.0F;
                cam.vz = -1.0F;
            }
        }
        fidx++;
    } else if (mtype & NJD_MTYPE_VEC_3) {
        if (fidx >= fn_count) {
            return;
        }
        const NJS_MKEY_F *keys = (const NJS_MKEY_F *)p[fidx];
        if (keys && nb[fidx]) {
            float v[3];
            uint32_t lo = find_key_vec(keys, nb[fidx], fr_i);
            sample_cam_vec_linear(keys, lo, nb[fidx], nb_frame, frame, v);
            cam.vx = v[0];
            cam.vy = v[1];
            cam.vz = v[2];
            if (cam.vx * cam.vx + cam.vy * cam.vy + cam.vz * cam.vz <=
                1.0e-12F) {
                cam.vx = 0.0F;
                cam.vy = 0.0F;
                cam.vz = -1.0F;
            }
        }
        fidx++;
    }
    if (mtype & NJD_MTYPE_ROLL_6) {
        if (fidx >= fn_count) {
            return;
        }
        const CamKeyA1 *keys = (const CamKeyA1 *)p[fidx];
        if (keys && nb[fidx]) {
            uint32_t lo = find_key_ang(keys, nb[fidx], fr_i);
            cam.roll = sample_cam_ang(keys, lo, nb[fidx], nb_frame, frame);
        }
        fidx++;
    }
    if (mtype & NJD_MTYPE_ANGLE_7) {
        if (fidx >= fn_count) {
            return;
        }
        const CamKeyA1 *keys = (const CamKeyA1 *)p[fidx];
        if (keys && nb[fidx]) {
            uint32_t lo = find_key_ang(keys, nb[fidx], fr_i);
            cam.ang = sample_cam_ang(keys, lo, nb[fidx], nb_frame, frame);
        }
        fidx++;
    }

    njSetCamera(&cam);
}

/* =========================================================================
 * Splines & Scalar Helpers
 * ========================================================================= */

void njBezierSpline(Float *idata, Float *odata, NJS_SPLINE *attr, Float fr)
{
    Int count = attr ? attr->iparam[0] : 0;
    if (count <= 0) {
        odata[0] = odata[1] = odata[2] = 0.0F;
        return;
    }
    /* Evaluate via de Casteljau on stack up to 32 points; scaled double
     * Bernstein fallback above (overflow- and alias-safe). */
    if (count <= 32) {
        float pts[32][3];
        float u = 1.0F - fr;
        for (Int i = 0; i < count; ++i) {
            pts[i][0] = idata[i * 3];
            pts[i][1] = idata[i * 3 + 1];
            pts[i][2] = idata[i * 3 + 2];
        }
        for (Int r = 1; r < count; ++r) {
            for (Int i = 0; i < count - r; ++i) {
                pts[i][0] = u * pts[i][0] + fr * pts[i + 1][0];
                pts[i][1] = u * pts[i][1] + fr * pts[i + 1][1];
                pts[i][2] = u * pts[i][2] + fr * pts[i + 1][2];
            }
        }
        odata[0] = pts[0][0];
        odata[1] = pts[0][1];
        odata[2] = pts[0][2];
        return;
    }

    Int deg = count - 1;
    double dfr = (double)fr;
    double du = 1.0 - dfr;
    double out0 = 0.0, out1 = 0.0, out2 = 0.0;
    for (Int i = 0; i <= deg; ++i) {
        double w = 1.0;
        Int k_fr = i;
        Int k_u = deg - i;
        for (Int k = 1; k <= i; ++k) {
            w = w * (double)(deg - k + 1) / (double)k;
            while (k_fr > 0 && (w > 1.0 || w < -1.0)) {
                w *= dfr;
                --k_fr;
            }
            while (k_u > 0 && (w > 1.0 || w < -1.0)) {
                w *= du;
                --k_u;
            }
        }
        while (k_fr-- > 0) {
            w *= dfr;
        }
        while (k_u-- > 0) {
            w *= du;
        }
        out0 += w * (double)idata[i * 3];
        out1 += w * (double)idata[i * 3 + 1];
        out2 += w * (double)idata[i * 3 + 2];
    }
    odata[0] = (Float)out0;
    odata[1] = (Float)out1;
    odata[2] = (Float)out2;
}

void njCubicBezierSpline(Float *idata, Float *odata, NJS_SPLINE *attr,
                         Float frame)
{
    (void)attr;
    float t = frame;
    float u = 1.0F - t;
    float w0 = u * u * u;
    float w1 = t * u * u * 3.0F;
    float w2 = t * t * u * 3.0F;
    float w3 = t * t * t;
    odata[0] = shz_fipr(w0, w1, w2, w3, idata[0], idata[3], idata[6], idata[9]);
    odata[1] =
        shz_fipr(w0, w1, w2, w3, idata[1], idata[4], idata[7], idata[10]);
    odata[2] =
        shz_fipr(w0, w1, w2, w3, idata[2], idata[5], idata[8], idata[11]);
}

Float(njRoundOff)(Float n)
{
    return shz_truncf(n);
}

Float njFraction(Float n)
{
    return n - shz_truncf(n);
}

/* =========================================================================
 * Geometric Distances & Bounding Volume Collision Checks
 * ========================================================================= */

#define COL_EPSILON 0.025F
#define COL_PARALLEL_COS 0.975F

static inline float vec_dist2(NJS_POINT3 a, NJS_POINT3 b)
{
    float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

Float njDistanceP2L(NJS_POINT3 *p, NJS_LINE *l, NJS_POINT3 *cp)
{
    float denom = l->vx * l->vx + l->vy * l->vy + l->vz * l->vz;
    float t = (denom > 0.0F)
                  ? ((l->vx * (p->x - l->px) + l->vy * (p->y - l->py) +
                      l->vz * (p->z - l->pz)) /
                     denom)
                  : 0.0F;
    float cx = l->vx * t + l->px;
    float cy = l->vy * t + l->py;
    float cz = l->vz * t + l->pz;
    if (cp) {
        cp->x = cx;
        cp->y = cy;
        cp->z = cz;
    }
    float dx = p->x - cx, dy = p->y - cy, dz = p->z - cz;
    float d2 = dx * dx + dy * dy + dz * dz;
    return (d2 < COL_EPSILON) ? 0.0F : fast_sqrt(d2);
}

Float njDistanceP2PL(NJS_POINT3 *p, NJS_PLANE *pl, NJS_POINT3 *cp)
{
    float d = -pl->vx * pl->px - pl->vy * pl->py - pl->vz * pl->pz;
    float side = pl->vx * p->x + pl->vy * p->y + pl->vz * p->z + d;
    float len2 = pl->vx * pl->vx + pl->vy * pl->vy + pl->vz * pl->vz;
    if (cp) {
        float t = (len2 > 0.0F) ? (-side / len2) : 0.0F;
        cp->x = pl->vx * t + p->x;
        cp->y = pl->vy * t + p->y;
        cp->z = pl->vz * t + p->z;
    }
    return shz_fabsf(side) * fast_inv_sqrt(len2);
}

static bool is_parallel_l2pl(const NJS_LINE *a, const NJS_PLANE *b)
{
    shz_vec3_t va = shz_vec3_init(a->vx, a->vy, a->vz);
    shz_vec3_t vb = shz_vec3_init(b->vx, b->vy, b->vz);
    float aa = shz_vec3_magnitude_sqr(va);
    float bb = shz_vec3_magnitude_sqr(vb);
    float ab = aa * bb;
    if (!(ab > 0.0F)) {
        return true;
    }
    float num = shz_vec3_dot(va, vb);
    if (SHZ_LIKELY(ab < 0x1p120F)) {
        return (num * num) < (COL_EPSILON * COL_EPSILON) * ab;
    }
    float den = fast_sqrt(aa) * fast_sqrt(bb);
    return (den <= 0.0F) || (shz_fabsf(num / den) < COL_EPSILON);
}

static bool is_parallel_l2l(const NJS_LINE *a, const NJS_LINE *b)
{
    shz_vec3_t va = shz_vec3_init(a->vx, a->vy, a->vz);
    shz_vec3_t vb = shz_vec3_init(b->vx, b->vy, b->vz);
    float aa = shz_vec3_magnitude_sqr(va);
    float bb = shz_vec3_magnitude_sqr(vb);
    float ab = aa * bb;
    if (!(ab > 0.0F)) {
        return true;
    }
    float num = shz_vec3_dot(va, vb);
    if (SHZ_LIKELY(ab < 0x1p120F)) {
        return (num * num) > (COL_PARALLEL_COS * COL_PARALLEL_COS) * ab;
    }
    float den = fast_sqrt(aa) * fast_sqrt(bb);
    return (den <= 0.0F) || (shz_fabsf(num / den) > COL_PARALLEL_COS);
}

Float njDistanceL2PL(NJS_LINE *l, NJS_PLANE *pl, NJS_POINT3 *cp)
{
    if (is_parallel_l2pl(l, pl)) {
        NJS_POINT3 orig = {l->px, l->py, l->pz};
        return njDistanceP2PL(&orig, pl, cp);
    }
    if (cp) {
        float d = -pl->vx * pl->px - pl->vy * pl->py - pl->vz * pl->pz;
        float side = pl->vx * l->px + pl->vy * l->py + pl->vz * l->pz + d;
        float slope = pl->vx * l->vx + pl->vy * l->vy + pl->vz * l->vz;
        float t = -side / slope;
        cp->x = l->vx * t + l->px;
        cp->y = l->vy * t + l->py;
        cp->z = l->vz * t + l->pz;
    }
    return 0.0F;
}

Float njDistanceL2L(NJS_LINE *a, NJS_LINE *b, NJS_POINT3 *out_a,
                    NJS_POINT3 *out_b)
{
    float ux = a->vx, uy = a->vy, uz = a->vz;
    float vx = b->vx, vy = b->vy, vz = b->vz;
    float uu = ux * ux + uy * uy + uz * uz;
    float vv = vx * vx + vy * vy + vz * vz;

    if (uu <= 0.0F) {
        NJS_POINT3 orig = {a->px, a->py, a->pz};
        if (out_a) {
            *out_a = orig;
        }
        return njDistanceP2L(&orig, b, out_b);
    }
    if (vv <= 0.0F) {
        NJS_POINT3 orig = {b->px, b->py, b->pz};
        if (out_b) {
            *out_b = orig;
        }
        return njDistanceP2L(&orig, a, out_a);
    }
    if (is_parallel_l2l(a, b)) {
        NJS_POINT3 orig = {a->px, a->py, a->pz};
        if (out_a) {
            *out_a = orig;
        }
        return njDistanceP2L(&orig, b, out_b);
    }

    /* Closest points between skew lines via 2x2 Gram determinant. */
    float wx = a->px - b->px, wy = a->py - b->py, wz = a->pz - b->pz;
    float uv = ux * vx + uy * vy + uz * vz;
    float uw = ux * wx + uy * wy + uz * wz;
    float vw = vx * wx + vy * wy + vz * wz;
    float det = uu * vv - uv * uv;
    float sc = (det > 1.0e-7F * uu * vv) ? ((uv * vw - vv * uw) / det) : 0.0F;

    NJS_POINT3 pa = {a->px + ux * sc, a->py + uy * sc, a->pz + uz * sc};
    NJS_POINT3 pb;
    Float dist = njDistanceP2L(&pa, b, &pb);
    if (out_a) {
        *out_a = pa;
    }
    if (out_b) {
        *out_b = pb;
    }
    return dist;
}

static void box_minmax(const NJS_BOX *b, NJS_POINT3 *mn, NJS_POINT3 *mx)
{
    *mn = b->v[0];
    *mx = b->v[0];
    for (unsigned i = 1U; i < 8U; ++i) {
        if (b->v[i].x < mn->x) {
            mn->x = b->v[i].x;
        }
        if (b->v[i].y < mn->y) {
            mn->y = b->v[i].y;
        }
        if (b->v[i].z < mn->z) {
            mn->z = b->v[i].z;
        }
        if (b->v[i].x > mx->x) {
            mx->x = b->v[i].x;
        }
        if (b->v[i].y > mx->y) {
            mx->y = b->v[i].y;
        }
        if (b->v[i].z > mx->z) {
            mx->z = b->v[i].z;
        }
    }
}

static void capsule_minmax(const NJS_CAPSULE *c, NJS_POINT3 *mn, NJS_POINT3 *mx)
{
    mn->x = ((c->c1.x < c->c2.x) ? c->c1.x : c->c2.x) - c->r;
    mn->y = ((c->c1.y < c->c2.y) ? c->c1.y : c->c2.y) - c->r;
    mn->z = ((c->c1.z < c->c2.z) ? c->c1.z : c->c2.z) - c->r;
    mx->x = ((c->c1.x > c->c2.x) ? c->c1.x : c->c2.x) + c->r;
    mx->y = ((c->c1.y > c->c2.y) ? c->c1.y : c->c2.y) + c->r;
    mx->z = ((c->c1.z > c->c2.z) ? c->c1.z : c->c2.z) + c->r;
}

static void sphere_minmax(const NJS_SPHERE *s, NJS_POINT3 *mn, NJS_POINT3 *mx)
{
    mn->x = s->c.x - s->r;
    mn->y = s->c.y - s->r;
    mn->z = s->c.z - s->r;
    mx->x = s->c.x + s->r;
    mx->y = s->c.y + s->r;
    mx->z = s->c.z + s->r;
}

static inline bool aabb_overlap(const NJS_POINT3 *min1, const NJS_POINT3 *max1,
                                const NJS_POINT3 *min2, const NJS_POINT3 *max2)
{
    /* Positive comparisons reject NaN on broad-phase exit. */
    return max1->x >= min2->x && min1->x <= max2->x && max1->y >= min2->y &&
           min1->y <= max2->y && max1->z >= min2->z && min1->z <= max2->z;
}

static inline bool col_finite_f(float x)
{
    union {
        float f;
        uint32_t u;
    } u = {x};
    return (u.u & 0x7f800000U) != 0x7f800000U;
}

static inline bool col_finite_pt3(const NJS_POINT3 *p)
{
    return col_finite_f(p->x) && col_finite_f(p->y) && col_finite_f(p->z);
}

static bool col_finite_box(const NJS_BOX *b)
{
    if (!b) {
        return false;
    }
    for (unsigned i = 0; i < 8U; ++i) {
        if (!col_finite_pt3(&b->v[i])) {
            return false;
        }
    }
    return true;
}

static inline bool col_finite_sphere(const NJS_SPHERE *s)
{
    return s && col_finite_pt3(&s->c) && col_finite_f(s->r) && s->r >= 0.0F;
}

static inline bool col_finite_capsule(const NJS_CAPSULE *c)
{
    return c && col_finite_pt3(&c->c1) && col_finite_pt3(&c->c2) &&
           col_finite_f(c->r) && c->r >= 0.0F;
}

Int njCollisionCheckSS(NJS_SPHERE *s1, NJS_SPHERE *s2)
{
    if (!col_finite_sphere(s1) || !col_finite_sphere(s2)) {
        return 0;
    }
    float rsum = s1->r + s2->r;
    return vec_dist2(s1->c, s2->c) < rsum * rsum;
}

Int njCollisionCheckSC(NJS_SPHERE *sphere, NJS_CAPSULE *capsule)
{
    if (!col_finite_sphere(sphere) || !col_finite_capsule(capsule)) {
        return 0;
    }
    NJS_POINT3 min1, max1, min2, max2;
    sphere_minmax(sphere, &min1, &max1);
    capsule_minmax(capsule, &min2, &max2);
    if (!aabb_overlap(&min1, &max1, &min2, &max2)) {
        return 0;
    }

    float vx = capsule->c2.x - capsule->c1.x;
    float vy = capsule->c2.y - capsule->c1.y;
    float vz = capsule->c2.z - capsule->c1.z;
    float len2 = vx * vx + vy * vy + vz * vz;
    float t = 0.0F;
    if (len2 > 1.0e-12F) {
        t = ((sphere->c.x - capsule->c1.x) * vx +
             (sphere->c.y - capsule->c1.y) * vy +
             (sphere->c.z - capsule->c1.z) * vz) /
            len2;
        if (t < 0.0F) {
            t = 0.0F;
        } else if (t > 1.0F) {
            t = 1.0F;
        }
    }
    NJS_POINT3 closest = {capsule->c1.x + vx * t, capsule->c1.y + vy * t,
                          capsule->c1.z + vz * t};
    float rsum = sphere->r + capsule->r;
    return vec_dist2(sphere->c, closest) < rsum * rsum;
}

Int njCollisionCheckCC(NJS_CAPSULE *h1, NJS_CAPSULE *h2)
{
    if (!col_finite_capsule(h1) || !col_finite_capsule(h2)) {
        return 0;
    }
    NJS_POINT3 min1, max1, min2, max2;
    capsule_minmax(h1, &min1, &max1);
    capsule_minmax(h2, &min2, &max2);
    if (!aabb_overlap(&min1, &max1, &min2, &max2)) {
        return 0;
    }

    /* Exact segment-to-segment minimum squared distance. */
    float d1x = h1->c2.x - h1->c1.x;
    float d1y = h1->c2.y - h1->c1.y;
    float d1z = h1->c2.z - h1->c1.z;
    float d2x = h2->c2.x - h2->c1.x;
    float d2y = h2->c2.y - h2->c1.y;
    float d2z = h2->c2.z - h2->c1.z;
    float rx = h1->c1.x - h2->c1.x;
    float ry = h1->c1.y - h2->c1.y;
    float rz = h1->c1.z - h2->c1.z;

    float a = d1x * d1x + d1y * d1y + d1z * d1z;
    float e = d2x * d2x + d2y * d2y + d2z * d2z;
    float f = d2x * rx + d2y * ry + d2z * rz;
    float s = 0.0F, t = 0.0F;

    if (a <= 1.0e-12F && e <= 1.0e-12F) {
        s = t = 0.0F;
    } else if (a <= 1.0e-12F) {
        s = 0.0F;
        t = f / e;
        if (t < 0.0F) {
            t = 0.0F;
        } else if (t > 1.0F) {
            t = 1.0F;
        }
    } else {
        float c = d1x * rx + d1y * ry + d1z * rz;
        if (e <= 1.0e-12F) {
            t = 0.0F;
            s = -c / a;
            if (s < 0.0F) {
                s = 0.0F;
            } else if (s > 1.0F) {
                s = 1.0F;
            }
        } else {
            float b = d1x * d2x + d1y * d2y + d1z * d2z;
            float denom = a * e - b * b;
            if (denom > 1.0e-6F * a * e) {
                s = (b * f - c * e) / denom;
                if (s < 0.0F) {
                    s = 0.0F;
                } else if (s > 1.0F) {
                    s = 1.0F;
                }
            }
            t = (b * s + f) / e;
            if (t < 0.0F) {
                t = 0.0F;
                s = -c / a;
                if (s < 0.0F) {
                    s = 0.0F;
                } else if (s > 1.0F) {
                    s = 1.0F;
                }
            } else if (t > 1.0F) {
                t = 1.0F;
                s = (b - c) / a;
                if (s < 0.0F) {
                    s = 0.0F;
                } else if (s > 1.0F) {
                    s = 1.0F;
                }
            }
        }
    }

    NJS_POINT3 p1 = {h1->c1.x + d1x * s, h1->c1.y + d1y * s,
                     h1->c1.z + d1z * s};
    NJS_POINT3 p2 = {h2->c1.x + d2x * t, h2->c1.y + d2y * t,
                     h2->c1.z + d2z * t};
    float rsum = h1->r + h2->r;
    return vec_dist2(p1, p2) < rsum * rsum;
}

/* Extract local center, orthonormal axes, and half-extents of an NJS_BOX. */
typedef struct {
    shz_vec3_t center;
    shz_vec3_t axis[3];
    float half[3];
} ObbFrame;

static ObbFrame extract_obb(const NJS_BOX *box)
{
    ObbFrame o;
    shz_vec3_t sum = shz_vec3_init(0.0F, 0.0F, 0.0F);
    for (unsigned i = 0; i < 8U; ++i) {
        sum = shz_vec3_add(sum, zam_load_vec3(&box->v[i]));
    }
    o.center = shz_vec3_scale(sum, 0.125F);

    shz_vec3_t v0 = zam_load_vec3(&box->v[0]);
    shz_vec3_t edges[3] = {
        shz_vec3_sub(zam_load_vec3(&box->v[1]), v0),
        shz_vec3_sub(zam_load_vec3(&box->v[3]), v0),
        shz_vec3_sub(zam_load_vec3(&box->v[4]), v0),
    };

    /* Construct a guaranteed orthonormal basis via Gram-Schmidt + completion.
     */
    shz_vec3_t u0 = shz_vec3_init(1.0F, 0.0F, 0.0F);
    int first = -1;
    for (int i = 0; i < 3; ++i) {
        float l = shz_vec3_magnitude(edges[i]);
        if (l > 1.0e-6F) {
            u0 = shz_vec3_scale(edges[i], 1.0F / l);
            first = i;
            break;
        }
    }

    shz_vec3_t u1 = shz_vec3_init(0.0F, 1.0F, 0.0F);
    float best_perp = 0.0F;
    for (int i = 0; i < 3; ++i) {
        if (i == first) {
            continue;
        }
        shz_vec3_t perp = shz_vec3_sub(
            edges[i], shz_vec3_scale(u0, shz_vec3_dot(edges[i], u0)));
        float l = shz_vec3_magnitude(perp);
        if (l > best_perp) {
            best_perp = l;
            u1 = shz_vec3_scale(perp, 1.0F / l);
        }
    }
    if (best_perp <= 1.0e-6F) {
        shz_vec3_t ref = (shz_fabsf(u0.x) < 0.9F)
                             ? shz_vec3_init(1.0F, 0.0F, 0.0F)
                             : shz_vec3_init(0.0F, 1.0F, 0.0F);
        shz_vec3_t perp =
            shz_vec3_sub(ref, shz_vec3_scale(u0, shz_vec3_dot(ref, u0)));
        u1 = shz_vec3_normalize_safe(perp);
    }
    shz_vec3_t u2 = shz_vec3_normalize_safe(shz_vec3_cross(u0, u1));
    o.axis[0] = u0;
    o.axis[1] = u1;
    o.axis[2] = u2;

    /* Project all 8 vertices onto the orthonormal frame for conservative OBB.
     */
    float h0 = 0.0F, h1 = 0.0F, h2 = 0.0F;
    for (unsigned i = 0; i < 8U; ++i) {
        shz_vec3_t d = shz_vec3_sub(zam_load_vec3(&box->v[i]), o.center);
        float p0 = shz_fabsf(shz_vec3_dot(d, o.axis[0]));
        float p1 = shz_fabsf(shz_vec3_dot(d, o.axis[1]));
        float p2 = shz_fabsf(shz_vec3_dot(d, o.axis[2]));
        if (p0 > h0) {
            h0 = p0;
        }
        if (p1 > h1) {
            h1 = p1;
        }
        if (p2 > h2) {
            h2 = p2;
        }
    }
    o.half[0] = h0;
    o.half[1] = h1;
    o.half[2] = h2;
    return o;
}

static float obb_point_dist2(const ObbFrame *o, shz_vec3_t pt)
{
    shz_vec3_t d = shz_vec3_sub(pt, o->center);
    float dist2 = 0.0F;
    for (unsigned a = 0; a < 3U; ++a) {
        float c = shz_vec3_dot(d, o->axis[a]);
        float excess = shz_fabsf(c) - o->half[a];
        if (excess > 0.0F) {
            dist2 += excess * excess;
        }
    }
    return dist2;
}

static float obb_local_dist2(const float a[3], const float d[3],
                             const float h[3], float t)
{
    float dist2 = 0.0F;
    for (unsigned k = 0; k < 3U; ++k) {
        float c = a[k] + d[k] * t;
        float excess = shz_fabsf(c) - h[k];
        if (excess > 0.0F) {
            dist2 += excess * excess;
        }
    }
    return dist2;
}

Int njCollisionCheckBS(NJS_BOX *box, NJS_SPHERE *sphere)
{
    if (!box || !col_finite_sphere(sphere)) {
        return 0;
    }
    NJS_POINT3 min1, max1, min2, max2;
    box_minmax(box, &min1, &max1);
    sphere_minmax(sphere, &min2, &max2);
    if (!aabb_overlap(&min1, &max1, &min2, &max2) || !col_finite_box(box)) {
        return 0;
    }

    ObbFrame o = extract_obb(box);
    return obb_point_dist2(&o, zam_load_vec3(&sphere->c)) <=
           sphere->r * sphere->r;
}

Int njCollisionCheckBC(NJS_BOX *box, NJS_CAPSULE *capsule)
{
    if (!box || !col_finite_capsule(capsule)) {
        return 0;
    }
    NJS_POINT3 min1, max1, min2, max2;
    box_minmax(box, &min1, &max1);
    capsule_minmax(capsule, &min2, &max2);
    if (!aabb_overlap(&min1, &max1, &min2, &max2) || !col_finite_box(box)) {
        return 0;
    }

    ObbFrame o = extract_obb(box);
    shz_vec3_t p0 = shz_vec3_sub(zam_load_vec3(&capsule->c1), o.center);
    shz_vec3_t seg =
        shz_vec3_sub(zam_load_vec3(&capsule->c2), zam_load_vec3(&capsule->c1));
    float a[3], d[3];
    for (unsigned k = 0; k < 3U; ++k) {
        a[k] = shz_vec3_dot(p0, o.axis[k]);
        d[k] = shz_vec3_dot(seg, o.axis[k]);
    }
    float r2 = capsule->r * capsule->r;
    if (obb_local_dist2(a, d, o.half, 0.0F) <= r2 ||
        obb_local_dist2(a, d, o.half, 1.0F) <= r2) {
        return 1;
    }

    /* Exact piecewise-quadratic minimum across slab-crossing intervals. */
    float ts[8] = {0.0F, 1.0F};
    unsigned nt = 2U;
    for (unsigned k = 0; k < 3U; ++k) {
        if (shz_fabsf(d[k]) <= 1.0e-7F) {
            continue;
        }
        float inv_d = 1.0F / d[k];
        float t0 = (-o.half[k] - a[k]) * inv_d;
        float t1 = (o.half[k] - a[k]) * inv_d;
        if (t0 > 0.0F && t0 < 1.0F) {
            ts[nt++] = t0;
        }
        if (t1 > 0.0F && t1 < 1.0F) {
            ts[nt++] = t1;
        }
    }
    for (unsigned i = 1U; i < nt; ++i) {
        float key = ts[i];
        unsigned j = i;
        while (j > 0U && ts[j - 1U] > key) {
            ts[j] = ts[j - 1U];
            --j;
        }
        ts[j] = key;
    }

    for (unsigned i = 0; i + 1U < nt; ++i) {
        float lo = ts[i];
        float hi = ts[i + 1U];
        if (hi <= lo) {
            continue;
        }
        float tm = 0.5F * (lo + hi);
        float qa = 0.0F, qb = 0.0F;
        for (unsigned k = 0; k < 3U; ++k) {
            float mid = a[k] + d[k] * tm;
            float c0;
            if (mid < -o.half[k]) {
                c0 = a[k] + o.half[k];
            } else if (mid > o.half[k]) {
                c0 = a[k] - o.half[k];
            } else {
                continue;
            }
            qa += d[k] * d[k];
            qb += c0 * d[k];
        }
        float t_star = (qa > 1.0e-12F) ? (-qb / qa) : lo;
        if (t_star < lo) {
            t_star = lo;
        } else if (t_star > hi) {
            t_star = hi;
        }
        if (obb_local_dist2(a, d, o.half, t_star) <= r2) {
            return 1;
        }
    }
    return 0;
}

Int njCollisionCheckBB(NJS_BOX *h1, NJS_BOX *h2)
{
    if (!h1 || !h2) {
        return 0;
    }
    NJS_POINT3 min1, max1, min2, max2;
    box_minmax(h1, &min1, &max1);
    box_minmax(h2, &min2, &max2);
    if (!aabb_overlap(&min1, &max1, &min2, &max2) || !col_finite_box(h1) ||
        !col_finite_box(h2)) {
        return 0;
    }

    /* 15-axis Separating Axis Theorem (Gottschalk OBB-OBB test). */
    ObbFrame a = extract_obb(h1);
    ObbFrame b = extract_obb(h2);
    float R[3][3], AbsR[3][3];
    for (unsigned i = 0; i < 3U; ++i) {
        for (unsigned j = 0; j < 3U; ++j) {
            R[i][j] = shz_vec3_dot(a.axis[i], b.axis[j]);
            AbsR[i][j] = shz_fabsf(R[i][j]) + 1.0e-5F;
        }
    }

    shz_vec3_t td = shz_vec3_sub(b.center, a.center);
    float t[3] = {
        shz_vec3_dot(td, a.axis[0]),
        shz_vec3_dot(td, a.axis[1]),
        shz_vec3_dot(td, a.axis[2]),
    };

    for (unsigned i = 0; i < 3U; ++i) {
        float ra = a.half[i];
        float rb = b.half[0] * AbsR[i][0] + b.half[1] * AbsR[i][1] +
                   b.half[2] * AbsR[i][2];
        if (shz_fabsf(t[i]) > ra + rb) {
            return 0;
        }
    }
    for (unsigned i = 0; i < 3U; ++i) {
        float ra = a.half[0] * AbsR[0][i] + a.half[1] * AbsR[1][i] +
                   a.half[2] * AbsR[2][i];
        float rb = b.half[i];
        float proj = t[0] * R[0][i] + t[1] * R[1][i] + t[2] * R[2][i];
        if (shz_fabsf(proj) > ra + rb) {
            return 0;
        }
    }

    /* 9 cross-product separating axes A_i x B_j. */
    if (shz_fabsf(t[2] * R[1][0] - t[1] * R[2][0]) >
        a.half[1] * AbsR[2][0] + a.half[2] * AbsR[1][0] +
            b.half[1] * AbsR[0][2] + b.half[2] * AbsR[0][1]) {
        return 0;
    }
    if (shz_fabsf(t[2] * R[1][1] - t[1] * R[2][1]) >
        a.half[1] * AbsR[2][1] + a.half[2] * AbsR[1][1] +
            b.half[0] * AbsR[0][2] + b.half[2] * AbsR[0][0]) {
        return 0;
    }
    if (shz_fabsf(t[2] * R[1][2] - t[1] * R[2][2]) >
        a.half[1] * AbsR[2][2] + a.half[2] * AbsR[1][2] +
            b.half[0] * AbsR[0][1] + b.half[1] * AbsR[0][0]) {
        return 0;
    }

    if (shz_fabsf(t[0] * R[2][0] - t[2] * R[0][0]) >
        a.half[0] * AbsR[2][0] + a.half[2] * AbsR[0][0] +
            b.half[1] * AbsR[1][2] + b.half[2] * AbsR[1][1]) {
        return 0;
    }
    if (shz_fabsf(t[0] * R[2][1] - t[2] * R[0][1]) >
        a.half[0] * AbsR[2][1] + a.half[2] * AbsR[0][1] +
            b.half[0] * AbsR[1][2] + b.half[2] * AbsR[1][0]) {
        return 0;
    }
    if (shz_fabsf(t[0] * R[2][2] - t[2] * R[0][2]) >
        a.half[0] * AbsR[2][2] + a.half[2] * AbsR[0][2] +
            b.half[0] * AbsR[1][1] + b.half[1] * AbsR[1][0]) {
        return 0;
    }

    if (shz_fabsf(t[1] * R[0][0] - t[0] * R[1][0]) >
        a.half[0] * AbsR[1][0] + a.half[1] * AbsR[0][0] +
            b.half[1] * AbsR[2][2] + b.half[2] * AbsR[2][1]) {
        return 0;
    }
    if (shz_fabsf(t[1] * R[0][1] - t[0] * R[1][1]) >
        a.half[0] * AbsR[1][1] + a.half[1] * AbsR[0][1] +
            b.half[0] * AbsR[2][2] + b.half[2] * AbsR[2][0]) {
        return 0;
    }
    if (shz_fabsf(t[1] * R[0][2] - t[0] * R[1][2]) >
        a.half[0] * AbsR[1][2] + a.half[1] * AbsR[0][2] +
            b.half[0] * AbsR[2][1] + b.half[1] * AbsR[2][0]) {
        return 0;
    }

    return 1;
}
#else
typedef int ninja_xform_host_unused;
#endif
