/* the game's matrix and vector functions in the port, in place of
 * src/motion/matrix.src, vector.src and radius.src. they work on XMTRX, the
 * current matrix that Ninja's functions in ninja_zam.h work on too.
 * zam_xmtrx_transform_points and zam_xmtrx_transform_vectors serve Ninja's
 * njCalcPoints and njCalcVectors as well */
#include <zam.h>
#include <sh4zam/shz_xmtrx.h>

#ifdef DREAMCAST
#include "draw/matrix.h"
#include "motion/vector.h"
#endif

static inline void transform_batch(const float *in, uint32_t in_stride,
                                   float *out, uint32_t out_stride,
                                   uint32_t count, float w)
{
    for (uint32_t i = 0; i < count; ++i) {
        const float *src = (const float *)((const char *)in + i * in_stride);
        float *dst = (float *)((char *)out + i * out_stride);
        shz_vec4_t v = shz_vec4_init(src[0], src[1], src[2], w);
        shz_vec4_t result = shz_xmtrx_transform_vec4(v);

        dst[0] = result.x;
        dst[1] = result.y;
        dst[2] = result.z;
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
