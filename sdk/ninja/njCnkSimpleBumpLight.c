#include <ninja.h>
#include <mathf.h>

extern Uint32 _nj_cnk_simple_bump_lt_color_;

#define FLOAT_BITS(v) (*(Sint32 *)&(v))
#define FLOAT_SIGN 0x80000000
#define FLOAT_MAGNITUDE 0x7fffffff
/* the bits of 2^-95. where x and z are both smaller in magnitude, they are too
 * small for minor / major */
#define TINY_BITS 0x10000000

/* the bits of octant, octant_base's index, besides bit 0, which is z_major */
#define X_NEGATIVE 2
#define Z_NEGATIVE 4

/* each entry's magnitude is the azimuth of an octant's major axis, in 1/256
 * turns from +X toward +Z. v's azimuth is |offset - entry|, so offset comes off
 * a positive entry and adds to any other */
static const Float octant_base[8] = {0.0F,   64.0F,   128.0F,  -64.0F,
                                     256.0F, -192.0F, -128.0F, 192.0F};

/* the y that any y with its sign set counts as. a v below the XZ plane then
 * counts as lying nearly in it */
#define BELOW_PLANE_Y 0.00001F

/* the quadratic r * (ATAN_LINEAR - r * ATAN_QUADRATIC) stands for atan r, in
 * 1/256 turns. it runs from 0 to 32 for r from 0 to 1. it meets atan at r of 0,
 * 0.5 and 1 */
#define ATAN_LINEAR 43.562812F
#define ATAN_QUADRATIC 11.562812F

/* a quarter turn, in 1/256 turns */
#define QUARTER_TURN 64.0F

/* the most a byte holds, as a float */
#define FULL_BYTE 255.0F

/* a packed color's alpha byte at 255 */
#define ALPHA_FULL 0xff000000

/* light direction v as the specular word of a bump-mapped vertex. the
 * low byte is v's angle about Y, in 1/256 turns from +Z toward -X. the next
 * byte is the part of v's length in the XZ plane, 255 for all of it. the top
 * byte is 0x80 */
Uint32 njCnkSimpleBumpLight(NJS_VECTOR *v)
{
    register Float *py;
    Float *pz;
    register Float xz_squared;
    Float major;
    register Float y;
    Float minor;
    Float angle;
    register Float strength;
    Float length_squared;
    register Float offset;
    register Float azimuth;
    register Int magnitude_mask;
    register Uint32 z_major;
    register Uint32 octant;
    register Uint32 color;

    z_major = 0;
    color = z_major;
    pz = &v->z;
    xz_squared = *pz * *pz + v->x * v->x;
    magnitude_mask = FLOAT_MAGNITUDE;

    /* major is the larger of x and z in magnitude. minor / major is then at
     * most 1. where both are under TINY_BITS, major and minor take 1 and 0. a
     * light straight up or down meets that case */
    if (((FLOAT_BITS(*pz) | FLOAT_BITS(v->x)) & magnitude_mask) < TINY_BITS) {
        major = 1.0F;
        minor = 0.0F;
    } else if ((FLOAT_BITS(v->x) & magnitude_mask) >=
               (FLOAT_BITS(*pz) & magnitude_mask)) {
        major = v->x;
        minor = *pz;
    } else {
        minor = v->x;
        major = *pz;
        z_major = 1;
    }

    py = &v->y;
    if (FLOAT_BITS(*py) & FLOAT_SIGN) {
        y = BELOW_PLANE_Y;
    } else {
        y = *py;
    }
    length_squared = xz_squared + y * y;

    octant = z_major;
    octant |= ((FLOAT_BITS(*pz) >> 29) & Z_NEGATIVE) |
              ((FLOAT_BITS(v->x) >> 30) & X_NEGATIVE);
    /* azimuth first holds |minor / major|. offset, its atan, is v's angle from
     * the major axis in 1/256 turns */
    azimuth = njAbs(minor / major);
    offset = (ATAN_LINEAR - azimuth * ATAN_QUADRATIC) * azimuth;
    azimuth = njAbs(offset - octant_base[octant]);
    strength = sqrtf(xz_squared / length_squared) * FULL_BYTE;

    /* the angle is the azimuth less QUARTER_TURN */
    angle = azimuth;
    angle -= QUARTER_TURN;
    /* @bug a negative angle wraps by 255, one short of a turn, so it comes out
     * one unit low */
    if (angle < 0.0F) {
        angle += 255.0F;
    }
    if (angle > FULL_BYTE) {
        color = 255;
    } else {
        color |= (Uint8)angle & 255;
    }
    if (strength > FULL_BYTE) {
        color |= 0xff00;
    } else {
        color |= ((Uint8)strength & 255) << 8;
    }
    color |= 0x80000000;
    return color;
}

/* set the color bump-mapped vertices take from r, g and b, each clamped to
 * 0 to 1. its alpha is ALPHA_FULL */
void njCnkSetSimpleBumpLightColor(Float r, Float g, Float b)
{
    r *= FULL_BYTE;
    g *= FULL_BYTE;
    b *= FULL_BYTE;
    if (r > FULL_BYTE) {
        r = FULL_BYTE;
    } else if (r < 0.0F) {
        r = 0.0F;
    }
    if (g > FULL_BYTE) {
        g = FULL_BYTE;
    } else if (g < 0.0F) {
        g = 0.0F;
    }
    if (b > FULL_BYTE) {
        b = FULL_BYTE;
    } else if (b < 0.0F) {
        b = 0.0F;
    }
    _nj_cnk_simple_bump_lt_color_ =
        ((Uint8)r << 16) | ((Uint8)g << 8) | (Uint8)b | ALPHA_FULL;
}
