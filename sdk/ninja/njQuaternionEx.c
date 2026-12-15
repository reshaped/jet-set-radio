#include <machine.h>
#include "ninja/njcnkmotion.h"

#ifdef NONMATCHING
#undef njQuaternionEx
void njQuaternionEx(NJS_QUATERNION *q)
{
    zam_njQuaternionEx(q);
}
#else
enum {
    M00,
    M01,
    M02,
    M03,
    M10,
    M11,
    M12,
    M13,
    M20,
    M21,
    M22,
    M23,
    M30,
    M31,
    M32,
    M33
};

void njQuaternionEx(register NJS_QUATERNION *q)
{
    NJS_MATRIX rotation = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1};
    NJS_MATRIX current;
    register Float(*rows)[4] = (Float(*)[4])current;
    Float scale, versine, cos_half;
    register Float sin_half, cos_sq, cosine, sine;
    register Float x, y, z;

    _builtin_st_ext(rows);
    cos_half = q->re;
    cos_sq = cos_half * cos_half;
    if (cos_sq > 0.0F) {
        if (cos_sq < 1.0F) {
            sin_half = _builtin_sqrtf(1.0F - cos_sq);
            scale = 1.0F / sin_half;
        } else {
            cos_sq = 1.0F;
            scale = sin_half = 0.0F;
        }
    } else {
        scale = sin_half = 1.0F;
    }

    /* the axis is q's vector part over the sine of half the angle */
    y = q->im[1] * scale;
    z = q->im[2] * scale;
    x = q->im[0];
    x *= scale;
    cosine = 2.0F * cos_sq - 1.0F;
    sine = 2.0F * cos_half * sin_half;
    versine = 1.0F - cosine;

    rotation[M00] = versine * x * x + cosine;
    rotation[M10] = versine * x * y - sine * z;
    rotation[M20] = versine * x * z + sine * y;
    rotation[M30] = 0.0F;
    rotation[M01] = versine * x * y + sine * z;
    rotation[M11] = versine * y * y + cosine;
    rotation[M21] = versine * y * z - sine * x;
    rotation[M31] = 0.0F;
    rotation[M02] = versine * x * z - sine * y;
    rotation[M12] = versine * y * z + sine * x;
    rotation[M22] = versine * z * z + cosine;
    rotation[M32] = 0.0F;
    rotation[M03] = 0.0F;
    rotation[M13] = 0.0F;
    rotation[M23] = 0.0F;
    rotation[M33] = 1.0F;

    _builtin_ftrv(&rotation[M00], (Float *)rows + M00);
    _builtin_ftrv(&rotation[M10], (Float *)rows + M10);
    _builtin_ftrv(&rotation[M20], (Float *)rows + M20);
    _builtin_ftrv(&rotation[M30], (Float *)rows + M30);
    _builtin_ld_ext(rows);
}
#endif
