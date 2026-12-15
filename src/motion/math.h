#ifndef JGR_MOTION_MATH_H
#define JGR_MOTION_MATH_H

/* Ninja's square root. a negative value gives -sqrt(-value) in the original,
 * and 0 in the port */
float njSqrt(float value);

/* the square root of x. the original gives x to FSQRT unchecked, and the port
 * returns 0 for a negative x */
float game_sqrt(float x);

/* value moved by step toward target, or target itself when it lies less than
 * step away */
float approach_value(float value, float target, float step);

/* atan2(y, x) in 1/65536 turns, from -0x7fff to 0x8000. x and y both zero
 * give a quarter turn */
int game_angle(float y, float x);

#ifdef NONMATCHING
/* whether value is finite. the port builds with -ffast-math, which may fold
 * isfinite to 1, so this tests the exponent's bits */
static inline int finite_float(float value)
{
    enum { EXPONENT = 0x7f800000 };
    union {
        float value;
        unsigned bits;
    } word = {value};
    return (word.bits & EXPONENT) != EXPONENT;
}
#endif

#endif
