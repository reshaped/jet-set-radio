/* SH4ZAM helpers that the port's engine, Ninja and game code share */
#ifndef ZAM_H
#define ZAM_H

#include <stdint.h>
#include <sg_xpt.h>
#include <sh4zam/shz_cdefs.h>
#include <sh4zam/shz_vector.h>

#if defined(DREAMCAST) &&                                                      \
    (SHZ_BACKEND != SHZ_SH4 || !defined(__SH4_SINGLE_ONLY__))
#error                                                                         \
    "Dreamcast SH4ZAM helpers require the SH-4 back end under -m4-single-only"
#endif

#define ZAM_INLINE static inline __attribute__((always_inline))
#define ZAM_INLINE_FLAT static inline __attribute__((always_inline, flatten))

/* fail to compile unless zam_name's type is compatible with name's. name is
 * the function whose calls a macro sends to zam_name */
#define ZAM_ASSERT_COMPATIBLE(name)                                            \
    _Static_assert(__builtin_types_compatible_p(__typeof__(name),              \
                                                __typeof__(zam_##name)),       \
                   "zam_" #name " signature does not match " #name)

/* the squared distance below which Ninja's njDistanceP2P gives 0.
 * zam_njDistanceP2P and port_point_distance keep the cutoff. so a test of
 * their result for 0 passes where the original's would */
#define ZAM_SAME_POINT 0.025F

/* scale *v to unit length and return the length it had. with use_fsqrt, that
 * length comes from FSQRT, as in the game's normalize_vector. without it, the
 * length is the square times FSRRA's reciprocal root, as in Ninja's
 * njUnitVector */
ZAM_INLINE float zam_normalize(shz_vec3_t *v, bool use_fsqrt)
{
    float square = shz_vec3_magnitude_sqr(*v);

    /* the square of a finite length can be subnormal or overflow. scaled by a
     * power of two, a vector with a normal component has a normal square.
     * FSQRT then gives the length, whatever use_fsqrt says */
    if (SHZ_UNLIKELY(square < 0x1p-126F || square >= 0x1p127F)) {
        bool small = square < 0x1p-126F;
        shz_vec3_t scaled = shz_vec3_scale(*v, small ? 0x1p66F : 0x1p-66F);

        *v = shz_vec3_normalize_safe(scaled);
        return shz_vec3_magnitude(scaled) * (small ? 0x1p-66F : 0x1p66F);
    }
    float inv = shz_inv_sqrtf_fsrra(square);
    *v = shz_vec3_scale(*v, inv);
    return use_fsqrt ? shz_sqrtf(square) : square * inv;
}

/* transform count points by XMTRX from in to out, or count vectors, which
 * ignore its translation. each is three floats, and a stride is the bytes
 * from one to the next. in may be out when the strides are equal */
void zam_xmtrx_transform_points(const float *in, uint32_t in_stride, float *out,
                                uint32_t out_stride, uint32_t count);
void zam_xmtrx_transform_vectors(const float *in, uint32_t in_stride,
                                 float *out, uint32_t out_stride,
                                 uint32_t count);

#endif
