/* Ninja's matrix and math calls as inline SH4ZAM, in the port. a call
 * written in C expands to its zam_ version. a function pointer, or a call
 * from assembly, still reaches the function in sdk/ninja/ */
#ifndef NINJA_ZAM_H
#define NINJA_ZAM_H

#include <zam.h>
#include <stdint.h>
#include <sh4zam/shz_matrix.h>
#include <sh4zam/shz_mem.h>
#include <sh4zam/shz_scalar.h>
#include <sh4zam/shz_trig.h>
#include <sh4zam/shz_vector.h>
#include <sh4zam/shz_xmtrx.h>

_Static_assert(sizeof(NJS_MATRIX) == sizeof(shz_mat4x4_t), "Ninja matrix size");
_Static_assert(sizeof(NJS_POINT3) == sizeof(shz_vec3_t), "Ninja point size");
#ifndef NINJA_DC_HOST_TEST
_Static_assert(_Alignof(shz_vec4_t) <= _Alignof(NJS_MATRIX),
               "Ninja matrix row alignment");
#endif

extern NJS_MATRIX *_nj_current_matrix_ptr_;
extern Int _nj_stack_size_;
extern Int _nj_max_stack_size_;
extern Int _nj_matrix_flag_;

ZAM_INLINE shz_vec3_t zam_load_vec3(const NJS_POINT3 *p)
{
    return shz_vec3_init(p->x, p->y, p->z);
}

ZAM_INLINE void zam_store_vec3(NJS_POINT3 *p, shz_vec3_t v)
{
    *p = shz_vec3_to(NJS_POINT3, v);
}

ZAM_INLINE shz_sincos_t zam_fsca(Angle ang)
{
    return shz_sincosu16((uint16_t)ang);
}

ZAM_INLINE Float zam_fsrra(Float n)
{
    return shz_inv_sqrtf_fsrra(n);
}

/* v's dot product with a column of a Ninja matrix. column points at its float
 * in the first row */
ZAM_INLINE Float zam_dot_column(const Float *column, shz_vec4_t v)
{
    return shz_fipr(v.x, v.y, v.z, v.w, column[0], column[4], column[8],
                    column[12]);
}

/* v as a row vector times m. an NJS_MATRIX need be only 4-byte aligned, and
 * SH4ZAM's transform requires shz_mat4x4_t's 8-byte alignment. any other m
 * takes four column dot products */
ZAM_INLINE shz_vec4_t zam_transform(const NJS_MATRIX *m, shz_vec4_t v)
{
    if ((uintptr_t)m % _Alignof(shz_mat4x4_t) == 0) {
        return shz_mat4x4_transform_vec4((const shz_mat4x4_t *)m, v);
    }
    return shz_vec4_init(zam_dot_column(*m, v), zam_dot_column(*m + 1, v),
                         zam_dot_column(*m + 2, v), zam_dot_column(*m + 3, v));
}

/* v as a row vector times m's upper 3x3. m's translation row is never read,
 * so it may hold anything */
ZAM_INLINE shz_vec3_t zam_transform_vec3(const NJS_MATRIX *m, shz_vec3_t v)
{
    if ((uintptr_t)m % _Alignof(shz_mat4x4_t) == 0) {
        return shz_mat4x4_transform_vec3((const shz_mat4x4_t *)m, v);
    }
    const Float *a = *m;
    shz_vec3_t x = shz_vec3_init(a[0], a[4], a[8]);
    shz_vec3_t y = shz_vec3_init(a[1], a[5], a[9]);
    shz_vec3_t z = shz_vec3_init(a[2], a[6], a[10]);

    return shz_vec3_dot3(v, x, y, z);
}

ZAM_INLINE void zam_copy_matrix(NJS_MATRIX *md, const NJS_MATRIX *ms)
{
    if ((((uintptr_t)md | (uintptr_t)ms) % _Alignof(shz_mat4x4_t)) == 0) {
        shz_mat4x4_copy((shz_mat4x4_t *)md, (const shz_mat4x4_t *)ms);
    } else {
        shz_memcpy4_16(*md, *ms);
    }
}

enum zam_axis { ZAM_X, ZAM_Y, ZAM_Z };

ZAM_INLINE void zam_turn(enum zam_axis axis, uint16_t angle)
{
    switch (axis) {
    case ZAM_X:
        shz_xmtrx_rotate_x_u16(angle);
        break;
    case ZAM_Y:
        shz_xmtrx_rotate_y_u16(angle);
        break;
    case ZAM_Z:
        shz_xmtrx_rotate_z_u16(angle);
        break;
    }
}

/* turn m about axis by angle, as zam_turn turns XMTRX, and leave XMTRX as it
 * was. the turn changes two of m's rows. it passes them through the two
 * columns of XMTRX whose indices match theirs, which are saved and
 * restored */
ZAM_INLINE void zam_turn_rows(NJS_MATRIX *m, enum zam_axis axis, uint16_t angle)
{
    unsigned first = axis == ZAM_X ? 1 : 0;
    unsigned second = axis == ZAM_Z ? 1 : 2;
    shz_vec4_t *a = &shz_vec4_deref(&(*m)[4 * first]);
    shz_vec4_t *b = &shz_vec4_deref(&(*m)[4 * second]);
    shz_vec4_t saved_a = shz_xmtrx_read_col(first);
    shz_vec4_t saved_b = shz_xmtrx_read_col(second);

    shz_xmtrx_write_col(first, *a);
    shz_xmtrx_write_col(second, *b);
    zam_turn(axis, angle);
    *a = shz_xmtrx_read_col(first);
    *b = shz_xmtrx_read_col(second);
    shz_xmtrx_write_col(first, saved_a);
    shz_xmtrx_write_col(second, saved_b);
}

/* the order in which a point turns about the axes, as Ninja's njRotateXYZ and
 * njRotateZXY name it. SH4ZAM's rotate calls name the same turns in reverse,
 * the order XMTRX is multiplied by them */
enum zam_order { ZAM_XYZ, ZAM_ZXY };

/* turn XMTRX by x, y and z about their axes, in the sequence order gives. a
 * turn about one axis alone takes one FSCA. turns about two or three axes go
 * to SH4ZAM's three-axis kernel, which takes three */
#if defined(DREAMCAST) && !defined(NINJA_DC_HOST_TEST)
void zam_rotate_current_body(uint16_t x, uint16_t y, uint16_t z,
                             enum zam_order order);

ZAM_INLINE void zam_rotate_current(uint16_t x, uint16_t y, uint16_t z,
                                   enum zam_order order)
{
    if ((x | y | z) != 0) {
        zam_rotate_current_body(x, y, z, order);
    }
}
#else
ZAM_INLINE_FLAT void zam_rotate_current(uint16_t x, uint16_t y, uint16_t z,
                                        enum zam_order order)
{
    if ((x | y | z) == 0) {
        return;
    }
    if ((y | z) == 0) {
        shz_xmtrx_rotate_x_u16(x);
    } else if ((x | z) == 0) {
        shz_xmtrx_rotate_y_u16(y);
    } else if ((x | y) == 0) {
        shz_xmtrx_rotate_z_u16(z);
    } else if (order == ZAM_ZXY) {
        shz_xmtrx_rotate_yxz_u16(y, x, z);
    } else {
        shz_xmtrx_rotate_zyx_u16(z, y, x);
    }
}
#endif

/* turn m by angx, angy and angz as zam_rotate_current turns XMTRX, and leave
 * XMTRX as it was */
ZAM_INLINE void zam_rotate_memory(NJS_MATRIX *m, Angle angx, Angle angy,
                                  Angle angz, enum zam_order order)
{
    uint16_t x = (uint16_t)angx;
    uint16_t y = (uint16_t)angy;
    uint16_t z = (uint16_t)angz;

    if ((x | y | z) == 0) {
        return;
    }
    if ((y | z) == 0) {
        zam_turn_rows(m, ZAM_X, x);
        return;
    }
    if ((x | z) == 0) {
        zam_turn_rows(m, ZAM_Y, y);
        return;
    }
    if ((x | y) == 0) {
        zam_turn_rows(m, ZAM_Z, z);
        return;
    }
    shz_mat4x4_t saved;

    shz_xmtrx_store_4x4(&saved);
    shz_xmtrx_load_unaligned_4x4(*m);
    if (order == ZAM_ZXY) {
        shz_xmtrx_rotate_yxz_u16(y, x, z);
    } else {
        shz_xmtrx_rotate_zyx_u16(z, y, x);
    }
    shz_xmtrx_store_unaligned_4x4(*m);
    shz_xmtrx_load_4x4(&saved);
}

/* store XMTRX in the current slot of Ninja's matrix stack, and return the
 * next slot, which becomes current. the caller must check and count the
 * depth. the store allocates the slot's two cache lines by MOVCA.L, which
 * loses whatever else they held. so the stack must start on a 32-byte
 * boundary, as src/motion/matrix_stack.c aligns it */
ZAM_INLINE NJS_MATRIX *zam_push_xmtrx(void)
{
    NJS_MATRIX *slot = _nj_current_matrix_ptr_;

    shz_xmtrx_store_aligned32_4x4((shz_mat4x4_t *)slot);
    _nj_current_matrix_ptr_ = slot + 1;
    return slot + 1;
}

ZAM_INLINE Bool zam_njPushMatrixEx(void)
{
    if (_nj_stack_size_ >= _nj_max_stack_size_) {
        return FALSE;
    }
    ++_nj_stack_size_;
    zam_push_xmtrx();
    return TRUE;
}
ZAM_ASSERT_COMPATIBLE(njPushMatrixEx);
#define njPushMatrixEx() zam_njPushMatrixEx()

ZAM_INLINE_FLAT Bool zam_njPopMatrixEx(void)
{
    Int depth = _nj_stack_size_ - 1;

    if (depth <= 0) {
        return FALSE;
    }
    _nj_stack_size_ = depth;
    --_nj_current_matrix_ptr_;
    shz_xmtrx_load_4x4((const shz_mat4x4_t *)_nj_current_matrix_ptr_);
    return TRUE;
}
ZAM_ASSERT_COMPATIBLE(njPopMatrixEx);
#define njPopMatrixEx() zam_njPopMatrixEx()

ZAM_INLINE Bool zam_njPushMatrix(NJS_MATRIX *m)
{
    NJS_MATRIX *next;

    if (_nj_stack_size_ >= _nj_max_stack_size_) {
        return FALSE;
    }
    ++_nj_stack_size_;
    next = zam_push_xmtrx();
    if (m == NULL) {
        shz_xmtrx_store_aligned32_4x4((shz_mat4x4_t *)next);
    } else {
        shz_xmtrx_load_unaligned_4x4(*m);
    }
    return TRUE;
}
ZAM_ASSERT_COMPATIBLE(njPushMatrix);
#define njPushMatrix(m) zam_njPushMatrix(m)

ZAM_INLINE_FLAT Bool zam_njPopMatrix(Uint32 n)
{
    if (_nj_stack_size_ <= 0 || n >= (Uint32)_nj_stack_size_) {
        return FALSE;
    }
    _nj_stack_size_ -= (Int)n;
    _nj_current_matrix_ptr_ -= n;
    shz_xmtrx_load_4x4((const shz_mat4x4_t *)_nj_current_matrix_ptr_);
    return TRUE;
}
ZAM_ASSERT_COMPATIBLE(njPopMatrix);
#define njPopMatrix(n) zam_njPopMatrix(n)

/* from here through zam_njCalcVector, a wrapper whose m or md is null works
 * on XMTRX inline. it hands any other m or md to sdk/ninja/'s function, out
 * of line. the call puts that function's name in parentheses, so that its
 * macro doesn't expand. zam_njGetMatrix alone never tests m. it copies XMTRX
 * to m inline, so m must not be null */
ZAM_INLINE void zam_njUnitMatrix(NJS_MATRIX *m)
{
    if (m == NULL) {
        shz_xmtrx_init_identity();
    } else {
        (njUnitMatrix)(m);
    }
}
ZAM_ASSERT_COMPATIBLE(njUnitMatrix);
#define njUnitMatrix(m) zam_njUnitMatrix(m)

ZAM_INLINE void zam_njGetMatrix(NJS_MATRIX *m)
{
    shz_xmtrx_store_unaligned_4x4(*m);
}
ZAM_ASSERT_COMPATIBLE(njGetMatrix);
#define njGetMatrix(m) zam_njGetMatrix(m)

ZAM_INLINE void zam_njSetMatrix(NJS_MATRIX *md, NJS_MATRIX *ms)
{
    if (md == NULL) {
        shz_xmtrx_load_unaligned_4x4(*ms);
    } else {
        (njSetMatrix)(md, ms);
    }
}
ZAM_ASSERT_COMPATIBLE(njSetMatrix);
#define njSetMatrix(md, ms) zam_njSetMatrix(md, ms)

ZAM_INLINE void zam_njMultiMatrix(NJS_MATRIX *md, NJS_MATRIX *ms)
{
    if (md == NULL) {
        shz_xmtrx_apply_unaligned_4x4(*ms);
    } else {
        (njMultiMatrix)(md, ms);
    }
}
ZAM_ASSERT_COMPATIBLE(njMultiMatrix);
#define njMultiMatrix(md, ms) zam_njMultiMatrix(md, ms)

ZAM_INLINE void zam_njTranslate(NJS_MATRIX *m, Float x, Float y, Float z)
{
    if (m == NULL) {
        shz_xmtrx_translate(x, y, z);
    } else {
        (njTranslate)(m, x, y, z);
    }
}
ZAM_ASSERT_COMPATIBLE(njTranslate);
#define njTranslate(m, x, y, z) zam_njTranslate(m, x, y, z)

ZAM_INLINE void zam_njScale(NJS_MATRIX *m, Float sx, Float sy, Float sz)
{
    if (m == NULL) {
        shz_xmtrx_scale(sx, sy, sz);
    } else {
        (njScale)(m, sx, sy, sz);
    }
}
ZAM_ASSERT_COMPATIBLE(njScale);
#define njScale(m, sx, sy, sz) zam_njScale(m, sx, sy, sz)

ZAM_INLINE void zam_njRotateX(NJS_MATRIX *m, Angle ang)
{
    if (m == NULL) {
        shz_xmtrx_rotate_x_u16((uint16_t)ang);
    } else {
        (njRotateX)(m, ang);
    }
}
ZAM_ASSERT_COMPATIBLE(njRotateX);
#define njRotateX(m, ang) zam_njRotateX(m, ang)

ZAM_INLINE void zam_njRotateY(NJS_MATRIX *m, Angle ang)
{
    if (m == NULL) {
        shz_xmtrx_rotate_y_u16((uint16_t)ang);
    } else {
        (njRotateY)(m, ang);
    }
}
ZAM_ASSERT_COMPATIBLE(njRotateY);
#define njRotateY(m, ang) zam_njRotateY(m, ang)

ZAM_INLINE void zam_njRotateZ(NJS_MATRIX *m, Angle ang)
{
    if (m == NULL) {
        shz_xmtrx_rotate_z_u16((uint16_t)ang);
    } else {
        (njRotateZ)(m, ang);
    }
}
ZAM_ASSERT_COMPATIBLE(njRotateZ);
#define njRotateZ(m, ang) zam_njRotateZ(m, ang)

ZAM_INLINE void zam_njRotateXYZ(NJS_MATRIX *m, Angle angx, Angle angy,
                                Angle angz)
{
    if (m == NULL) {
        zam_rotate_current((uint16_t)angx, (uint16_t)angy, (uint16_t)angz,
                           ZAM_XYZ);
    } else {
        (njRotateXYZ)(m, angx, angy, angz);
    }
}
ZAM_ASSERT_COMPATIBLE(njRotateXYZ);
#define njRotateXYZ(m, angx, angy, angz) zam_njRotateXYZ(m, angx, angy, angz)

ZAM_INLINE void zam_njRotateZXY(NJS_MATRIX *m, Angle angx, Angle angy,
                                Angle angz)
{
    if (m == NULL) {
        zam_rotate_current((uint16_t)angx, (uint16_t)angy, (uint16_t)angz,
                           ZAM_ZXY);
    } else {
        (njRotateZXY)(m, angx, angy, angz);
    }
}
ZAM_ASSERT_COMPATIBLE(njRotateZXY);
#define njRotateZXY(m, angx, angy, angz) zam_njRotateZXY(m, angx, angy, angz)

ZAM_INLINE void zam_njUnitRotPortion(NJS_MATRIX *m)
{
    if (m == NULL) {
        shz_vec4_t c0 = shz_xmtrx_read_col(0);
        shz_vec4_t c1 = shz_xmtrx_read_col(1);
        shz_vec4_t c2 = shz_xmtrx_read_col(2);

        shz_xmtrx_write_col(0, shz_vec4_init(1.0F, 0.0F, 0.0F, c0.w));
        shz_xmtrx_write_col(1, shz_vec4_init(0.0F, 1.0F, 0.0F, c1.w));
        shz_xmtrx_write_col(2, shz_vec4_init(0.0F, 0.0F, 1.0F, c2.w));
    } else {
        (njUnitRotPortion)(m);
    }
}
ZAM_ASSERT_COMPATIBLE(njUnitRotPortion);
#define njUnitRotPortion(m) zam_njUnitRotPortion(m)

ZAM_INLINE void zam_njUnitTransPortion(NJS_MATRIX *m)
{
    if (m == NULL) {
        shz_xmtrx_write_col(3, shz_vec4_init(0.0F, 0.0F, 0.0F, 1.0F));
    } else {
        (njUnitTransPortion)(m);
    }
}
ZAM_ASSERT_COMPATIBLE(njUnitTransPortion);
#define njUnitTransPortion(m) zam_njUnitTransPortion(m)

/* the rest compiles only where ninja.h is included, and the game never
 * includes it. the game declares many of these calls with its own types, such
 * as Vec3 and Angles. tools/gcc.py also renames some of them for the game,
 * such as njSqrt to port_sqrt. the macros below would clash with both */
#ifdef NINJA_H

ZAM_INLINE void zam_njTranslateEx(NJS_VECTOR *v)
{
    shz_xmtrx_translate(v->x, v->y, v->z);
}
ZAM_ASSERT_COMPATIBLE(njTranslateEx);
#define njTranslateEx(v) zam_njTranslateEx(v)

ZAM_INLINE void zam_njScaleEx(NJS_VECTOR *v)
{
    shz_xmtrx_scale(v->x, v->y, v->z);
}
ZAM_ASSERT_COMPATIBLE(njScaleEx);
#define njScaleEx(v) zam_njScaleEx(v)

ZAM_INLINE void zam_njRotateEx(Angle *ang, Sint32 lv)
{
    zam_rotate_current((uint16_t)ang[0], (uint16_t)ang[1], (uint16_t)ang[2],
                       lv > 0 ? ZAM_ZXY : ZAM_XYZ);
}
ZAM_ASSERT_COMPATIBLE(njRotateEx);
#define njRotateEx(ang, lv) zam_njRotateEx(ang, lv)

ZAM_INLINE void zam_njCalcPoint(NJS_MATRIX *m, NJS_POINT3 *ps, NJS_POINT3 *pd)
{
    if (m == NULL) {
        zam_store_vec3(pd, shz_xmtrx_transform_point3(zam_load_vec3(ps)));
    } else {
        (njCalcPoint)(m, ps, pd);
    }
}
ZAM_ASSERT_COMPATIBLE(njCalcPoint);
#define njCalcPoint(m, ps, pd) zam_njCalcPoint(m, ps, pd)

ZAM_INLINE void zam_njCalcVector(NJS_MATRIX *m, NJS_VECTOR *vs, NJS_VECTOR *vd)
{
    shz_vec3_t v;

    if (m != NULL) {
        (njCalcVector)(m, vs, vd);
        return;
    }
    v = shz_xmtrx_transform_vec3(zam_load_vec3(vs));
    if (_nj_matrix_flag_) {
        v = shz_vec3_normalize_safe(v);
    }
    zam_store_vec3(vd, v);
}
ZAM_ASSERT_COMPATIBLE(njCalcVector);
#define njCalcVector(m, vs, vd) zam_njCalcVector(m, vs, vd)

ZAM_INLINE Float zam_njInnerProduct(NJS_VECTOR *v1, NJS_VECTOR *v2)
{
    return shz_vec3_dot(zam_load_vec3(v1), zam_load_vec3(v2));
}
ZAM_ASSERT_COMPATIBLE(njInnerProduct);
#define njInnerProduct(v1, v2) zam_njInnerProduct(v1, v2)

ZAM_INLINE Float zam_njOuterProduct(NJS_VECTOR *v1, NJS_VECTOR *v2,
                                    NJS_VECTOR *ov)
{
    shz_vec3_t out = shz_vec3_cross(zam_load_vec3(v1), zam_load_vec3(v2));

    zam_store_vec3(ov, out);
    return shz_vec3_magnitude(out);
}
ZAM_ASSERT_COMPATIBLE(njOuterProduct);
#define njOuterProduct(v1, v2, ov) zam_njOuterProduct(v1, v2, ov)

ZAM_INLINE Float zam_njScalor(NJS_VECTOR *v)
{
    return shz_vec3_magnitude(zam_load_vec3(v));
}
ZAM_ASSERT_COMPATIBLE(njScalor);
#define njScalor(v) zam_njScalor(v)

ZAM_INLINE Float zam_njScalor2(NJS_VECTOR *v)
{
    return shz_vec3_magnitude_sqr(zam_load_vec3(v));
}
ZAM_ASSERT_COMPATIBLE(njScalor2);
#define njScalor2(v) zam_njScalor2(v)

ZAM_INLINE void zam_njAddVector(NJS_VECTOR *vd, NJS_VECTOR *vs)
{
    zam_store_vec3(vd, shz_vec3_add(zam_load_vec3(vd), zam_load_vec3(vs)));
}
ZAM_ASSERT_COMPATIBLE(njAddVector);
#define njAddVector(vd, vs) zam_njAddVector(vd, vs)

ZAM_INLINE void zam_njSubVector(NJS_VECTOR *vd, NJS_VECTOR *vs)
{
    zam_store_vec3(vd, shz_vec3_sub(zam_load_vec3(vd), zam_load_vec3(vs)));
}
ZAM_ASSERT_COMPATIBLE(njSubVector);
#define njSubVector(vd, vs) zam_njSubVector(vd, vs)

ZAM_INLINE Float zam_njUnitVector(NJS_VECTOR *v)
{
    shz_vec3_t vec = zam_load_vec3(v);
    Float length = zam_normalize(&vec, false);

    zam_store_vec3(v, vec);
    return length;
}
ZAM_ASSERT_COMPATIBLE(njUnitVector);
#define njUnitVector(v) zam_njUnitVector(v)

ZAM_INLINE Float zam_njDistanceP2P(NJS_POINT3 *p1, NJS_POINT3 *p2)
{
    Float d2 = shz_vec3_distance_sqr(zam_load_vec3(p1), zam_load_vec3(p2));

    return d2 < ZAM_SAME_POINT ? 0.0F : shz_sqrtf_fsrra(d2);
}
ZAM_ASSERT_COMPATIBLE(njDistanceP2P);
#define njDistanceP2P(p1, p2) zam_njDistanceP2P(p1, p2)

ZAM_INLINE Float zam_njSqrt(Float n)
{
    if (SHZ_UNLIKELY(n == 0.0F)) {
        return 0.0F;
    }
    return n < 0.0F ? -shz_sqrtf_fsrra(-n) : shz_sqrtf_fsrra(n);
}
ZAM_ASSERT_COMPATIBLE(njSqrt);
#define njSqrt(n) zam_njSqrt(n)

ZAM_INLINE Float zam_njInvertSqrt(Float n)
{
    return n < 0.0F ? -zam_fsrra(-n) : zam_fsrra(n);
}
ZAM_ASSERT_COMPATIBLE(njInvertSqrt);
#define njInvertSqrt(n) zam_njInvertSqrt(n)

ZAM_INLINE Float zam_njRoundOff(Float n)
{
    return shz_truncf(n);
}
ZAM_ASSERT_COMPATIBLE(njRoundOff);
#define njRoundOff(n) zam_njRoundOff(n)

ZAM_INLINE Float zam_njSin(Angle n)
{
    return zam_fsca(n).sin;
}
ZAM_ASSERT_COMPATIBLE(njSin);
#define njSin(n) zam_njSin(n)

ZAM_INLINE Float zam_njCos(Angle n)
{
    return zam_fsca(n).cos;
}
ZAM_ASSERT_COMPATIBLE(njCos);
#define njCos(n) zam_njCos(n)

ZAM_INLINE Float zam_njTan(Angle n)
{
    return shz_sincos_tanf(zam_fsca(n));
}
ZAM_ASSERT_COMPATIBLE(njTan);
#define njTan(n) zam_njTan(n)

#endif

#endif
