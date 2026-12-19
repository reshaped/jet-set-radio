/* the game's matrix and vector functions in the port, in place of
 * src/motion/matrix.src, vector.src and radius.src. they work on XMTRX, the
 * current matrix that Ninja's functions in ninja_zam.h work on too.
 * zam_xmtrx_transform_points and zam_xmtrx_transform_vectors serve Ninja's
 * njCalcPoints and njCalcVectors as well */
#include <zam.h>
#include <sh4zam/shz_mem.h>
#include <sh4zam/shz_xmtrx.h>

#ifdef DREAMCAST
#include "draw/matrix.h"
#include "motion/vector.h"
#endif

static inline void transform_batch(const float *in, uint32_t in_stride,
                                   float *out, uint32_t out_stride,
                                   uint32_t count, float w)
{
    const char *sp = (const char *)in;
    char *dp = (char *)out;
    for (; count >= 2U;
         count -= 2U, sp += 2U * in_stride, dp += 2U * out_stride) {
        if (count > 4U) {
            SHZ_PREFETCH(sp + 4U * in_stride);
        }
        const float *s0 = (const float *)sp;
        const float *s1 = (const float *)(sp + in_stride);
        shz_vec4_t v0 = shz_vec4_init(s0[0], s0[1], s0[2], w);
        shz_vec4_t v1 = shz_vec4_init(s1[0], s1[1], s1[2], w);
        shz_vec4_t r0 = shz_xmtrx_transform_vec4(v0);
        shz_vec4_t r1 = shz_xmtrx_transform_vec4(v1);
        float *d0 = (float *)dp;
        float *d1 = (float *)(dp + out_stride);
        d0[0] = r0.x;
        d0[1] = r0.y;
        d0[2] = r0.z;
        d1[0] = r1.x;
        d1[1] = r1.y;
        d1[2] = r1.z;
    }
    if (count) {
        const float *s0 = (const float *)sp;
        shz_vec4_t r0 =
            shz_xmtrx_transform_vec4(shz_vec4_init(s0[0], s0[1], s0[2], w));
        float *d0 = (float *)dp;
        d0[0] = r0.x;
        d0[1] = r0.y;
        d0[2] = r0.z;
    }
}

void zam_xmtrx_transform_points(const float *in, uint32_t in_stride, float *out,
                                uint32_t out_stride, uint32_t count)
{
    transform_batch(in, in_stride, out, out_stride, count, 1.0F);
}

void zam_xmtrx_transform_vectors(const float *in, uint32_t in_stride,
                                 float *out, uint32_t out_stride,
                                 uint32_t count)
{
    transform_batch(in, in_stride, out, out_stride, count, 0.0F);
}

#ifdef DREAMCAST
__attribute__((noinline)) void zam_rotate_current_body(uint16_t x, uint16_t y,
                                                       uint16_t z,
                                                       enum zam_order order)
{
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

void matrix_identity(void)
{
    shz_xmtrx_init_identity();
}

void matrix_push(void)
{
    zam_push_xmtrx();
    ++_nj_stack_size_;
}

void matrix_pop(void)
{
    NJS_MATRIX *slot = _nj_current_matrix_ptr_ - 1;

    _nj_current_matrix_ptr_ = slot;
    --_nj_stack_size_;
    shz_xmtrx_load_4x4((const shz_mat4x4_t *)slot);
}

void matrix_push_identity(void)
{
    matrix_push();
    shz_xmtrx_init_identity();
}

void rotate_x(int angle)
{
    if (angle) {
        shz_xmtrx_rotate_x_u16((uint16_t)angle);
    }
}

void rotate_y(int angle)
{
    if (angle) {
        shz_xmtrx_rotate_y_u16((uint16_t)angle);
    }
}

void rotate_z(int angle)
{
    if (angle) {
        shz_xmtrx_rotate_z_u16((uint16_t)angle);
    }
}

void translate(float x, float y, float z)
{
    shz_xmtrx_translate(x, y, z);
}

void translate_x(float x)
{
    shz_xmtrx_translate(x, 0.0F, 0.0F);
}

void translate_y(float y)
{
    shz_xmtrx_translate(0.0F, y, 0.0F);
}

void translate_z(float z)
{
    shz_xmtrx_translate(0.0F, 0.0F, z);
}

void scale_matrix(float x, float y, float z)
{
    shz_xmtrx_scale(x, y, z);
}

void scale_x(float x)
{
    shz_xmtrx_scale(x, 1.0F, 1.0F);
}

void scale_y(float y)
{
    shz_xmtrx_scale(1.0F, y, 1.0F);
}

void scale_z(float z)
{
    shz_xmtrx_scale(1.0F, 1.0F, z);
}

/* 1/sqrt(3) to the four places src/motion/radius.src gives it. a vector with
 * it on each axis is 1 long, within 0.0001 */
#define INV_SQRT3 0.5774F

float transform_radius(float radius)
{
    /* the length the current matrix gives a vector radius long along
     * (1, 1, 1), counting all four components. a scale that stretches one
     * axis more than the others gives less than radius times that stretch */
    float d = INV_SQRT3 * radius;
    shz_vec4_t diagonal = shz_vec4_init(d, d, d, 0.0F);
    return shz_vec4_magnitude(shz_xmtrx_transform_vec4(diagonal));
}

void transform_point(Vec3 *src, Vec3 *dst)
{
    shz_vec3_t out =
        shz_xmtrx_transform_point3(shz_vec3_init(src->x, src->y, src->z));

    *dst = (Vec3){out.x, out.y, out.z};
}

void transform_points(Vec3 *src, Vec3 *dst, unsigned count)
{
    zam_xmtrx_transform_points(&src->x, sizeof *src, &dst->x, sizeof *dst,
                               count);
}

void transform_vector(Vec3 *src, Vec3 *dst)
{
    shz_vec3_t out =
        shz_xmtrx_transform_vec3(shz_vec3_init(src->x, src->y, src->z));

    *dst = (Vec3){out.x, out.y, out.z};
}

void transform_vectors(Vec3 *src, Vec3 *dst, unsigned count)
{
    zam_xmtrx_transform_vectors(&src->x, sizeof *src, &dst->x, sizeof *dst,
                                count);
}

float normalize_vector(Vec3 *v)
{
    shz_vec3_t vec = shz_vec3_init(v->x, v->y, v->z);
    float length = zam_normalize(&vec, true);

    *v = (Vec3){vec.x, vec.y, vec.z};
    return length;
}
#endif
