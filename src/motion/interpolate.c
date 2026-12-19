#include "ninja_memory.h"
#include "motion/blend.h"
#if defined(DREAMCAST) && defined(__sh__) && defined(NONMATCHING)
#include <sh4zam/shz_quat.h>
#elif defined(NONMATCHING)
#include <math.h>
#endif

void interpolate_angles(Angles *out, Angles *a, Angles *b, float weight)
{
    blend_angles(out, a, b, weight);
}

void interpolate_quaternion(Quaternion *out, Quaternion *a, Quaternion *b,
                            float weight)
{
    if (weight == 0) {
        njMemCopy(out, a, sizeof(Quaternion));
    } else if (weight == 1) {
        njMemCopy(out, b, sizeof(Quaternion));
    } else {
#if defined(DREAMCAST) && defined(__sh__) && defined(NONMATCHING)
        shz_quat_t qa = shz_quat_load_wxyz(a);
        shz_quat_t qb = shz_quat_load_wxyz(b);
        shz_quat_store_wxyz(
            shz_quat_normalize_or(shz_quat_lerp(qa, qb, weight), qa), out);
#elif defined(NONMATCHING)
        /* the port takes the shorter arc and normalizes the blend. the original
         * does neither */
        float dot = a->w * b->w + a->x * b->x + a->y * b->y + a->z * b->z;
        float sign = dot < 0.0F ? -1.0F : 1.0F;
        float w = (sign * b->w - a->w) * weight + a->w;
        float x = (sign * b->x - a->x) * weight + a->x;
        float y = (sign * b->y - a->y) * weight + a->y;
        float z = (sign * b->z - a->z) * weight + a->z;
        float len_sq = w * w + x * x + y * y + z * z;
        if (len_sq > 0.0F) {
            float inv = 1.0F / (float)sqrt(len_sq);
            out->w = w * inv;
            out->x = x * inv;
            out->y = y * inv;
            out->z = z * inv;
        } else {
            njMemCopy(out, a, sizeof(Quaternion));
        }
#else
        out->w = (b->w - a->w) * weight + a->w;
        out->x = (b->x - a->x) * weight + a->x;
        out->y = (b->y - a->y) * weight + a->y;
        out->z = (b->z - a->z) * weight + a->z;
#endif
    }
}
