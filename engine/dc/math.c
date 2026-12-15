/* the game's and Ninja's vector and angle math, by SH4ZAM. an angle is in
 * 1/65536 turns. SH4ZAM takes its vectors by value, which load makes of
 * a Vec3 */
#include <sh4zam/shz_trig.h>
#include <zam.h>

#include "port.h"
#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/vector.h"

#define ANGLE_UNITS_PER_RADIAN ((float)ANGLE_HALF_TURN / SHZ_F_PI)

static inline shz_vec3_t load(const Vec3 *v)
{
    return shz_vec3_init(v->x, v->y, v->z);
}

float port_sin(int angle)
{
    return shz_sincosu16((unsigned short)angle).sin;
}

float port_cos(int angle)
{
    return shz_sincosu16((unsigned short)angle).cos;
}

float port_tan(int angle)
{
    return shz_sincos_tanf(shz_sincosu16((unsigned short)angle));
}

int port_angle(float y, float x)
{
    if (x == 0.0F) {
        return y < 0.0F ? -ANGLE_QUARTER_TURN : ANGLE_QUARTER_TURN;
    }
    if (y == 0.0F) {
        return x < 0.0F ? ANGLE_HALF_TURN : 0;
    }
    return (int)(shz_atan2f(y, x) * ANGLE_UNITS_PER_RADIAN);
}

int port_acos(float x)
{
    return (int)(shz_acosf(x) * ANGLE_UNITS_PER_RADIAN);
}

int angle_between_vectors(Vec3 *a, Vec3 *b)
{
    float radians = shz_vec3_angle_between(load(a), load(b));
    return (int)(radians * ANGLE_UNITS_PER_RADIAN);
}

void angles_to_vector(Angles *angles, Vec3 *direction)
{
    /* a yaw of 0 points along +z, and a quarter turn along +x. pitch raises
     * the vector toward +y */
    shz_sincos_t yaw = shz_sincosu16((uint16_t)angles->y);
    shz_sincos_t pitch = shz_sincosu16((uint16_t)angles->x);
    shz_vec3_t v = shz_vec3_from_sincos(yaw, pitch);
    *direction = (Vec3){v.y, v.z, v.x};
}

int step_angle(int current, int target, int step)
{
    int delta = (int16_t)((uint16_t)target - (uint16_t)current);
    if (delta > step) {
        return current + step;
    }
    if (delta < -step) {
        return current - step;
    }
    return target;
}

void interpolate_vector(Vec3 *out, Vec3 *a, Vec3 *b, float weight)
{
    shz_vec3_t value = shz_vec3_lerp(load(a), load(b), weight);
    *out = (Vec3){value.x, value.y, value.z};
}

void interpolate_short_angles(Angles *out, ShortAngles *a, ShortAngles *b,
                              float weight)
{
    /* each difference wraps to 16 bits before it scales, so it goes the short
     * way. it truncates toward 0 after it scales, and then adds to a */
    shz_vec3_t delta = shz_vec3_init(
        (int16_t)(b->x - a->x), (int16_t)(b->y - a->y), (int16_t)(b->z - a->z));
    delta = shz_vec3_scale(delta, weight);
    *out =
        (Angles){a->x + (int)delta.x, a->y + (int)delta.y, a->z + (int)delta.z};
}

float port_point_distance(Vec3 *a, Vec3 *b)
{
    float square = shz_vec3_distance_sqr(load(a), load(b));
    return square < ZAM_SAME_POINT ? 0.0F : shz_sqrtf_fsrra(square);
}

float port_sqrt(float x)
{
    if (SHZ_UNLIKELY(x <= 0.0F)) {
        return 0.0F;
    }
    return shz_sqrtf_fsrra(x);
}

float port_inv_sqrt(float x)
{
    if (SHZ_UNLIKELY(x == 0.0F)) {
        return 0.0F;
    }
    if (SHZ_UNLIKELY(x < 0.0F)) {
        return -shz_inv_sqrtf_fsrra(-x);
    }
    return shz_inv_sqrtf_fsrra(x);
}

float port_length(Vec3 *v)
{
    return shz_vec3_magnitude(load(v));
}

float port_length_sqr(Vec3 *v)
{
    return shz_vec3_magnitude_sqr(load(v));
}

float port_distance(Vec3 *a, Vec3 *b)
{
    return shz_vec3_distance(load(a), load(b));
}

float port_horizontal(Vec3 *a, Vec3 *b)
{
    shz_vec2_t first = shz_vec2_init(a->x, a->z);
    shz_vec2_t second = shz_vec2_init(b->x, b->z);
    return shz_vec2_distance(first, second);
}

float port_dot(Vec3 *a, Vec3 *b)
{
    return shz_vec3_dot(load(a), load(b));
}

void port_add(Vec3 *dst, Vec3 *src)
{
    shz_vec3_t sum = shz_vec3_add(load(dst), load(src));
    *dst = (Vec3){sum.x, sum.y, sum.z};
}

void port_sub(Vec3 *dst, Vec3 *src)
{
    shz_vec3_t diff = shz_vec3_sub(load(dst), load(src));
    *dst = (Vec3){diff.x, diff.y, diff.z};
}

void port_cross(Vec3 *a, Vec3 *b, Vec3 *out)
{
    shz_vec3_t result = shz_vec3_cross(load(a), load(b));
    *out = (Vec3){result.x, result.y, result.z};
}

float port_outer(Vec3 *a, Vec3 *b, Vec3 *out)
{
    shz_vec3_t result = shz_vec3_cross(load(a), load(b));
    *out = (Vec3){result.x, result.y, result.z};
    return shz_vec3_magnitude(result);
}

float port_unit(Vec3 *v)
{
    shz_vec3_t vector = load(v);
    float length = zam_normalize(&vector, false);

    *v = (Vec3){vector.x, vector.y, vector.z};
    return length;
}
